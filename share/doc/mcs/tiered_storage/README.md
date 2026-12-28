# Tiered storage

Keep a workflow's working set close to the processes that use it. A producer writes ordinary files on its node. A consumer on the same node can use them without a round trip through the shared filesystem. Only artifacts marked **persistent** travel to shared storage, and the copy can overlap the next stage of the workflow.

The workflow manager tells MCS when a file is ready, where it is needed and when it can go. Applications need no MCS library. This works best for immutable files with known producers and consumers, not as a transparent cache for arbitrary filesystem workloads.

- [Try a two-node workflow on one machine](#quick-start)
- [Choose a provider](#starting-the-service) and [tune it](#tuning)
- [Plan a workflow](#workflow-manager-contract)
- [Control artifacts](#control-commands) and [wait for inputs](#waiting)
- [Handle errors](#errors-and-context) and [retry](#retrying-operations)
- [Stop the service](#stopping-the-service) or [use C++](#c-api)

## Quick start

This Bash example uses two directory providers to stand in for two nodes. They share one backing directory but have separate local files and catalogs. Run the blocks in order in the same shell, with the installed MCS binaries on `PATH`. No FUSE mount or privileges are needed.

Start with fresh directories on a Linux filesystem that supports no-overwrite publication (see [Paths and filesystems](#paths-and-filesystems)):

```bash
set -eu
root=$(mktemp -d /tmp/mcs-tiered.XXXXXXXX)
mkdir "$root/a" "$root/b" "$root/shared"
for node in a b; do
  mcs_tiered_storage_provider_directory \
    --local-directory "$root/$node" --backing "$root/shared" \
    --control-path "$root/control-$node"
done

ctl() {
  local node=$1
  shift
  mcs_tiered_storage_control "$@" --control-path "$root/control-$node"
}
```

Publish a persistent result and a temporary scratch file on A. Close each file before renaming it into place. A successful `produced` means MCS accepted the files, **not** that the export has finished.

```bash
printf 'answer: 42\n' > "$root/a/result.partial"
mv "$root/a/result.partial" "$root/a/result"
printf 'local work\n' > "$root/a/scratch.partial"
mv "$root/a/scratch.partial" "$root/a/scratch"
ctl a artifact produced \
  --path-persistence "$root/a/result persistent" \
  --path-persistence "$root/a/scratch temporary"
```

Ask B for the same **relative name** under B's local root. `wait start` waits for publication and imports the result. Opening a missing file alone never triggers an import.

```bash
ctl b wait start --path-persistence "$root/b/result persistent" \
  --timeout-milliseconds 10000 --correlation-id analysis-42
cmp "$root/a/result" "$root/b/result"
cat "$root/b/result"
test ! -e "$root/shared/scratch"
```

After the local consumers finish, reclaim space on A. Eviction deletes the temporary file but keeps the persistent backing copy. A can fetch the result again without restarting the service:

```bash
ctl a artifact evict --path "$root/a/result" --path "$root/a/scratch"
test ! -e "$root/a/result"
test ! -e "$root/a/scratch"
cmp "$root/shared/result" "$root/b/result"
ctl a artifact list --output json
ctl a wait start --path-persistence "$root/a/result persistent" \
  --timeout-milliseconds 10000
cmp "$root/a/result" "$root/b/result"
```

Finish both services' work. This example needs no permanent output, so it then evicts B's copy and deliberately deletes the result on A. **Skip `forget` for results you intend to keep.**

```bash
ctl a service finalize
ctl b service finalize
ctl b artifact evict --path "$root/b/result"
ctl a artifact forget --path "$root/a/result"
test ! -e "$root/shared/result"
for node in a b; do
  kill -TERM "$(cat "$root/control-$node/PID")"
done
```

Once both control directories disappear, remove the empty directories with `rmdir "$root/a" "$root/b" "$root/shared" "$root"`. If a step fails, leave the directories intact, inspect the catalog with `ctl a artifact list` or `ctl b artifact list`, and follow [Stopping the service](#stopping-the-service).

## Workflow-manager contract

Use one service per participating node and a fresh namespace per workflow. The workflow manager, not FUSE, enforces these rules:

1. **Choose unique names.** All nodes use the same backing directory. The relative path below each local root is the shared identity. There is no workflow ID, version check or producer election. A stale backing file can satisfy a wait or conflict with a new export.
2. **Publish once.** Write under an unpublished name, close the file, rename it atomically within the local filesystem, then announce it. Never overwrite, truncate, rename, link or unlink a published file. Do not reuse a released name.
3. **Schedule by persistence.** Keep temporary files and all their consumers on the producing node. For persistent files, run `wait start` on each consuming node before starting the reader. Give applications local paths, not paths in backing storage.
4. **Manage space and readers.** Budget for peak live data, concurrent transfers and staging files. There is no automatic eviction, reader tracking or distributed invalidation. Coordinate retries and cleanup across nodes yourself.
5. **Finish on every node.** Stop producers, finish announcements and retries, and require successful finalization on each service before declaring success. A service, mount or node failure is a workflow failure: catalogs are in memory and restart recovery is not provided.

### Paths and filesystems

Use absolute, valid UTF-8 artifact paths below the local root. The local and backing roots must also be valid UTF-8. MCS preserves Unicode bytes without normalizing them. Malformed artifact paths are rejected at construction, including during RPC decoding, before a batch is submitted. Null bytes are not allowed in managed filenames.

Path identity is lexical: `/mnt/data` and `/mnt/./data` identify the same artifact. Artifact paths and configured mountpoints must not contain `..` components. No symlink is allowed below either root, including a dangling link or a link to another entry inside the root. This applies to ancestors as well as the file. Hard-linked regular files are supported: each path is a separate artifact and transfers do not preserve hard-link relationships. Keep published data immutable through all aliases and open descriptors. Eviction and forgetting remove only the managed names. Other links and open descriptors can keep the storage allocated.

Keep roots, parent directories, files and staging names stable during operations. MCS opens parent directories without following symlinks and rechecks entries as needed. A directory descriptor can still refer to a moved directory, and inspection followed by removal is not an atomic identity check. Do not race the service with external changes.

Before copying to an unknown destination mount, MCS tests publication with empty temporary files in the actual destination directory. It caches the result by mount ID, or by device ID when mount IDs are unavailable. (Device IDs cannot distinguish bind mounts.) Keep mounts and their publication capabilities stable while MCS runs.

MCS prefers atomic no-replace rename (`RENAME_NOREPLACE`), then anonymous staging (`O_TMPFILE`) linked via `/proc/self/fd`, then a hard link from named staging followed by removal of the staging name. If none is supported, the transfer fails before copying data. All three methods publish only complete files and never replace an existing destination. The named-link method briefly exposes two names for the published file. If removing the staging name fails, the transfer reports failure and preserves the source and published file. A crash can also leave the staging name behind. A retry may encounter the existing destination. There is no automatic recovery. With anonymous staging, close can fail after publication.

- MCS preserves the nine `rwx` permission bits observed at source open, independent of umask. Setuid, setgid and sticky bits are rejected. Staging files start at `0000`. Failure to set and verify the final mode prevents publication.
- Ownership, group membership, ACLs, timestamps and other metadata are not copied. Destination defaults and inherited ACLs can change effective access. New parent directories use destination defaults and the service's umask.
- Staging files are resized before copying. This does not reserve physical space. With FUSE `Storage` content, importing into a new file allocates one segment and zero-fills it before copying.

## Starting the service

Build with `MCS_TIERED_STORAGE=ON` for the directory provider and control CLI. The optional FUSE provider additionally requires `MCS_FUSE=ON` and `MCS_TIERED_STORAGE_PROVIDER_FUSE=ON`.

For the remaining examples, set `LOCAL`, `SHARED` and `CONTROL` to absolute paths on the current node. For example, for a local trial:

```bash
demo=$(mktemp -d /tmp/mcs-provider.XXXXXXXX)
LOCAL=$demo/local
SHARED=$demo/backing
CONTROL=$demo/control
mkdir "$LOCAL" "$SHARED"
```

In production, point `SHARED` at the workflow directory on the already-mounted shared filesystem. Keep `CONTROL` local, use a short path for the Unix socket, and give the service a writable parent. `CONTROL` must not exist. Both providers create it with `socket` and `PID` inside and remove it during normal shutdown.

All three directories must be pairwise disjoint: none may equal or contain another, including through symlinks. Providers reject overlaps and dangling links before creating directories or mounting. The overlap diagnostic lists all three typed paths. Bind-mount aliases are not detected. Keep the roots disjoint throughout the service lifetime.

Choose **one** provider:

```bash
mcs_tiered_storage_provider_directory \
  --local-directory "${LOCAL:?}" --backing "${SHARED:?}" \
  --control-path "${CONTROL:?}"
```

The directory provider requires both storage directories to exist. `LOCAL` must be empty, including hidden files and subdirectories, on every start. The provider never clears it, mounts it or watches it for new files. This is a good fit for existing node-local scratch space.

```bash
mcs_tiered_storage_provider_fuse --content Vector \
  --mountpoint "${LOCAL:?}" --backing "${SHARED:?}" \
  --control-path "${CONTROL:?}"
```

The FUSE provider creates missing storage directories. Use an empty mountpoint. `Vector` and `Realloc` hold file contents in process memory. For a configurable storage backend, see [FUSE storage](#fuse-storage). Content selection is fixed for the mount's lifetime.

Both commands daemonize by default. Success means the control endpoint is ready and, for FUSE, the filesystem is mounted. Startup failures reach the caller. After startup, background diagnostics go to `/dev/null`. Use `--mcs-daemon-foreground` for supervision or debugging. Enclose native FUSE options in matching, repeatable sections such as `'[[FUSE' -f -o auto_unmount 'FUSE]]'`. Both `-f` and `-d` keep the provider in the foreground.

### FUSE storage

Instead of the `Vector` command above, this example gives the mount a one-GiB heap limit:

```bash
mcs_tiered_storage_provider_fuse --content Storage \
  --storage 'Heap (Limit 1073741824)' \
  --storage-size-max 'Heap::Size::Max()' \
  --storage-size-used 'Heap::Size::Used()' \
  --storage-segment-create 'Heap::Segment::Create (Nothing)' \
  --storage-segment-remove 'Heap::Segment::Remove()' \
  --storage-chunk-description 'Heap::Chunk::Description()' \
  --mountpoint "${LOCAL:?}" --backing "${SHARED:?}" \
  --control-path "${CONTROL:?}"
```

`Storage` also supports `Files` for local disk, `SHMEM` for POSIX shared memory and `Virtual`. Use a separate storage directory or unique shared memory prefix. See the [FUSE executable guide](../fuse/bin/README.md) in a FUSE build for the backend-specific parameters and examples.

### Tuning

Both providers accept `--name value` or `--name=value` in any order. Use positive decimal integers. Zero, negative, malformed, out-of-range, duplicate and unknown tuning options fail startup.

| Option | Default | Controls |
| --- | ---: | --- |
| `--mcs-backing-poll-milliseconds` | 250 | Remote discovery interval |
| `--mcs-transfer-buffer-bytes` | 1048576 | Buffer per active copy |
| `--mcs-export-worker-count` | 1 | Concurrent exports |
| `--mcs-export-queue-capacity` | 64 | Waiting exports |
| `--mcs-import-worker-count` | 1 | Concurrent imports |
| `--mcs-import-queue-capacity` | 64 | Waiting imports |

These are starting points, not measured optima. Shorter polling delays reduce discovery latency at the cost of shared metadata traffic. Larger buffers can reduce syscall overhead. Budget one per active transfer. Queue capacity excludes running work. A full export queue can block `produced`. A full import queue leaves the wait pending until capacity or a polling wakeup allows another attempt.

The providers run control RPC on two threads separate from the transfer workers. `produced`, `evict`, `forget` and `finalize` can block. One blocked handler leaves room for another request, but two can delay even inspection and cancellation. Do not rely on a separate CLI connection to guarantee responsiveness.

## Control commands

Run `mcs_tiered_storage_control` on the node whose service you want to manage. Pass its control **directory**, not the socket file. Use `--help` alone or after a group and command. Output defaults to human readable. Use `--output json` for automation.

| Group | Commands | C++ control client |
| --- | --- | --- |
| `artifact` | produced, status, list, evict, forget | `artifact()` |
| `wait` | start, list, cancel | `wait()` |
| `service` | finalize, abort | `service()` |

For the examples below, define this Bash helper once:

```bash
control() {
  mcs_tiered_storage_control "$@" --control-path "${CONTROL:?}" \
    --output json
}
```

`artifact produced` and `wait start` take repeated `--path-persistence` arguments. Each is **one string**, split at the last whitespace into a nonempty path and `temporary` or `persistent`. Earlier spaces belong to the path, but trailing whitespace is an error. `status`, `evict` and `forget` take repeated `--path` arguments. Supply at least one path, with no duplicates after lexical normalization.

```bash
printf 'sample\n' > "$LOCAL/run 7.partial"
mv "$LOCAL/run 7.partial" "$LOCAL/run 7"
control artifact produced --path-persistence "$LOCAL/run 7 persistent"
control artifact status --path "$LOCAL/run 7"
```

### Listing the local catalog

`control artifact list` needs no paths. It returns an unordered snapshot of this service's catalog, including released artifacts, without inspecting either filesystem. An empty catalog returns `[]`. `status` validates the requested paths, including symlink checks, and reports `unknown` for unregistered names. Neither query can discover unregistered backing files, report pending imports, check other nodes or establish that recorded copies still exist. Use `wait list` for live requests. Catalog queries remain available after `finalize` and `abort` while the provider is reachable.

| State | What the service recorded |
| --- | --- |
| `local_temporary` | Local only. Eviction is permanent. |
| `local_dirty` | Persistent, not yet exported. |
| `copying` | Export in progress. |
| `local_and_backing` | Both copies available. |
| `backing_only` | Local copy evicted. Wait to import it. |
| `export_failed` | Export failed. Inspect the error and retry. |
| `released` | Terminal state. The name cannot be reused. |

### Waiting

```bash
control wait start --path-persistence "$LOCAL/run 7 persistent" \
  --timeout-milliseconds 10000 --correlation-id run-7
```

The CLI waits for the batch to finish. Success means **local availability**, not completed export. A producer can read its own `local_dirty` or `copying` artifact immediately. A missing temporary artifact, a persistence mismatch or a released name is unavailable.

For persistent inputs not available locally, MCS polls backing storage. A missing entry stays pending. A non-regular final entry or a non-directory ancestor below the backing root is a validation failure, not a reason to poll forever. Symlinks have a separate validation error. Local notifications can wake waits early. Concurrent waits share an admitted import for the same artifact.

**The timeout is not a wall-clock limit on the command.** One steady clock deadline starts in the service coroutine after batch preparation, not during CLI setup, connection or RPC dispatch. It caps polling delays but cannot interrupt synchronous filesystem checks. MCS checks the batch before testing expiry, so even zero milliseconds can admit an import. Only unresolved entries become `timed_out`. Queued and running imports continue. Waiting again can reuse them.

Omit the timeout for an unlimited wait. Negative values and finite timeouts outside the clock's range are rejected. The maximum `std::chrono::milliseconds` value denotes no deadline. Prefer a finite timeout: disconnecting or killing a client does **not** cancel its request. An abandoned wait can import a file published much later.

### Inspecting and cancelling waits

From another shell on the same node, use the same `CONTROL` and `control` helper. List live waits, identify the request, and copy its `wait_id` when prompted:

```bash
control wait list
read -r -p 'Wait ID to cancel: ' wait_id
control wait cancel --wait-id "${wait_id:?}"
```

`wait list` inspects neither filesystem. Each entry has a `wait_id`, `correlation_id`, `elapsed_ms`, `timeout_ms` (`null` for unlimited), `requested_count` and `pending` paths with persistence. The correlation label is 1 to 256 UTF-8 bytes and need not be unique. Omitting `--correlation-id` uses the label `default`. Only the service-generated ID selects a wait. Finished waits are not retained and their IDs do not match after a restart. There is no automatic limit on the number or lifetime of abandoned waits.

Cancellation returns `requested`, `already_requested` while still pending, or `not_pending` (nonzero exit) for a finished or unknown ID. It preserves completed outcomes. Unresolved entries become `unavailable` with type `wait_cancelled`. Once accepted, cancellation prevents that wait from admitting further imports. It affects neither other waits nor transfers already admitted.

### Evicting artifacts

Use `control artifact evict --path "$LOCAL/run 7"` to free local space when no local reader needs the file. For a persistent artifact, MCS waits for pending export and checks the backing file before deleting the local copy. An export failure leaves the local copy intact. Repeated eviction of `backing_only` or `released` does no further I/O. Use `wait start` to restore a persistent file.

For a temporary artifact, eviction deletes the **only** copy. Wait until all consumers and possible retries are done.

### Forgetting artifacts

Use `control artifact forget --path "$LOCAL/run 7"` only at the end of the artifact's lifetime. Stop conflicting operations and finish all consumers and retries on **every** node first. Evict other nodes' local copies before forgetting on one service that knows the artifact. `forget` does not delete remote local files or invalidate remote catalogs. Do not use those stale entries again.

- `forget` removes registered local and shared copies without importing `backing_only` data. A queued or failed export does not establish ownership of a conflicting backing file. Unknown paths return `unknown` without deleting anything.
- Removal waits for a running transfer of that artifact. Queued workers skip released entries. Waits that observe release report `unavailable`.
- Removal is not atomic across tiers. Missing managed copies count as removed. A local removal failure leaves backing untouched. If backing removal then fails, the state is `backing_only`. Fix the cause and repeat `forget` for that path.
- Success records `released` with the original persistence. Repeating `forget` succeeds, but neither `wait` nor `produced --retry` restores it. `forget` is allowed after `finalize`, but not after `abort`. It can deliberately remove a previously finalized output.

### Errors and context

Check **both** the exit code and the response. An artifact batch is not a transaction. Successfully processed entries are not rolled back when another fails. JSON is an array, not a map. Match entries by `location`, never by position. For example, after successful persistent eviction:

```json
[
  {
    "location": "/mnt/run 7",
    "outcome": {
      "status": {
        "path": "/mnt/run 7",
        "persistence": "persistent",
        "state": "backing_only",
        "error": null
      }
    }
  }
]
```

Path-based results use the caller's absolute spelling for the location and successful status path. `list` uses the first recorded absolute spelling. Relative paths are internal identities, not status payloads.

The batch succeeds only if every outcome is `status`. This includes a successful query reporting `export_failed`: inspect `state` and `error`. Other outcomes are `unknown`, `timed_out`, `invalid`, `conflict`, `unavailable` and `failed`. The last four carry a stable `type`, human-readable `message` and structured `context`. For example, an occupied destination can produce this `outcome`:

```json
{
  "conflict": {
    "type": "artifact_already_exists",
    "message": "artifact '/mnt/run 7' already exists at '/shared/run 7'",
    "context": {
      "artifact": "/mnt/run 7",
      "location": "/shared/run 7"
    }
  }
}
```

Branch on the category and `type`, not message text. Context varies:

- `artifact` identifies the request, while `location` can identify another filesystem entry, such as an offending backing ancestor. State or persistence conflicts can include `existing` and `requested`.
- `validation` distinguishes `symlink`, `not_regular_file`, `hard_links` and `file_type_mismatch`. The last reports `expected` (`regular_file` or `directory`) and the observed numeric `mode`.
- I/O failures include `diagnostic` and `native_error` (either `null` or a `category` and numeric `value`). Service-wide errors can have empty context. The enclosing entry still identifies the location.

Not every failure has a batch response. Argument, connection and formatting errors can leave stdout empty. JSON formatting rejects malformed UTF-8, including in external diagnostics. Keep stderr separate and do not interpret missing output as an empty catalog or proof that no work ran. See [Graceful stop](#graceful-stop) for finalization errors.

### Retrying operations

There are no automatic transfer retries. Correct the cause first, then retry only affected paths. If a response was lost, the operation may have completed. Inspect the catalog before resubmitting. Ordinary `produced` is not universally idempotent: an existing destination can be a conflict. Never delete a conflicting file just to force a retry.

| Failure | Next step |
| --- | --- |
| Registration rejected | Fix and resubmit while admission is open. |
| Export failed | Keep the original file. Use `produced --retry`. |
| Import failed | Correct the cause, then call `wait start` again. |
| Wait timed out | Wait again with a new deadline or abandon the request. |
| Removal failed | Fix the cause, then repeat `evict` or `forget`. |

For example, after correcting a backing storage error:

```bash
control artifact produced --retry \
  --path-persistence "$LOCAL/run 7 persistent"
control service finalize
```

`--retry` accepts existing persistent artifacts with unchanged identity, content and persistence. It schedules failed or unscheduled dirty exports, never duplicates a pending export, and treats completed exports including `backing_only` as successful no-ops. It can wait for an earlier attempt or queue capacity. A newly scheduled retry reports `local_dirty`, not completed publication. An export failure reported by `evict` needs this retry, not another eviction.

The first `wait` or `evict` to consume a recorded transfer error gets its detailed diagnostic. A later call may report only the failed state. An unconsumed import error can surface on the next wait before a later wait schedules a fresh import. Successful export retry scheduling clears the previous error. A new failure records a new one. Failed validation or scheduling leaves the old export state and diagnostic intact.

## Stopping the service

Neither `service finalize` nor `service abort` stops the daemon, makes the mount read-only or closes the control endpoint. Stop application writes yourself. Choose one of the following sequences.

### Graceful stop

Stop new production and retries first. Finalization closes ordinary production admission, lets admitted batches finish scheduling, drains tracked work and checks the recorded states of persistent artifacts not explicitly forgotten. A failed finalization also closes admission. Explicit export retries remain possible. Finish them and **finalize again** before declaring success.

**Finalization is a publication barrier, not crash durability.** It does not reopen each backing file or `fsync` the file and its parent directory. Atomic rename prevents observing a partial publication but does not guarantee that data or directory entries survive a crash. Finalization does not join outstanding wait coroutines or prevent future imports. Finish or cancel live waits before taking down the service.

With `--output json`, successful finalization prints `{"ok":true}`. On a finalization exception, the CLI exits nonzero, prints a diagnostic to stderr and writes **no JSON to stdout**. RPC transports the exception as text, not the in-process `Unbacked` object. Keep the service running, inspect `artifact list` and `artifact status`, and retry failed exports or deliberately abort. Do not unmount automatically on failure.

For FUSE, use `&&` so unmount runs only after success:

```bash
control service finalize && fusermount3 -u "${LOCAL:?}"
```

For the directory provider:

```bash
control service finalize && kill -TERM "$(cat "${CONTROL:?}/PID")"
```

### Abortive stop

Abort only when losing unfinished work is acceptable. It rejects new production and retries, discards queued transfers and waits for admitted production and running copies. Concurrent aborts wait for the same shutdown. Pending waits are asked to finish with `service_aborted`. Abort is neither immediate nor a persistence check. Temporary and unexported data can be lost.

```bash
control service abort && fusermount3 -u "${LOCAL:?}"
```

For the directory provider, replace the unmount with `kill -TERM "$(cat "${CONTROL:?}/PID")"`. After an explicit abort the FUSE provider returns the FUSE loop's exit status. A clean unmount therefore succeeds, but an explicit `service finalize` still fails. Without an abort, the FUSE provider finalizes on loop exit. An export failure can make it exit unsuccessfully, too late for an online retry.

`SIGINT` and `SIGTERM` stop either provider. The directory provider aborts outstanding work on signal instead of implicitly finalizing. Neither a signal nor `SIGKILL` replaces the explicit publication barrier. `SIGKILL` also bypasses normal control-directory cleanup.

## C++ API

With the installed SDK, link `mcs::mcs` after calling `find_package (mcs REQUIRED COMPONENTS tiered_storage)` in CMake. The SDK consumer test builds and runs `test/install/consumer/tiered.cpp` from the source tree. It creates a service, publishes a file, finalizes, checks backing storage and forgets the file.

For an in-process service, pass absolute paths to existing directories. For example, with `local` and `backing` of type `std::filesystem::path`:

```cpp
namespace storage = mcs::tiered_storage;
auto const tuning
  { storage::Configuration::Tuning
    { .transfer_buffer_size = storage::configuration::transfer::BufferSize
        {65536UL}
    }
  };
auto service
  { storage::Service
    { storage::Configuration
      { storage::configuration::Mountpoint {local}
      , storage::configuration::Backing {backing}
      , tuning
      }
    }
  };
```

`Configuration` checks local/backing overlap at construction, not at service startup. `tiered_storage::error::Overlapping` exposes the typed directories in input order through `for_each_directory()`. Resolution errors propagate separately. `Tuning` and its queue configurations are aggregates, and omitted fields keep their defaults. Inspect the values with `tuning()`.

`Service` has a flat API. The RPC client's `artifact()`, `wait()` and `service()` views share one connection. To connect to either shipped provider, pass a Unix-domain stream endpoint at `CONTROL/socket`, where `CONTROL` is the provider's `--control-path`. Use `service.list()` or `client.artifact().list()` to list artifacts, and `service.produced (artifacts, true)` or `client.artifact().produced (artifacts, true)` for export retries.

- Both C++ wait entry points take the artifact batch, a `CorrelationID`, and a timeout, in that order. Supply a label explicitly, for example `CorrelationID {"default"}`. Pass `std::chrono::milliseconds::max()` for no deadline.
- `Service::wait` copies the batch and returns an Asio awaitable. Keep the service alive until completion or full cancellation cleanup. Keep the execution context running through completion handling. Neither `abort()` nor `finalize()` joins waits. Join them before destroying the service. Destruction aborts outstanding work.
- `client.wait().start()` returns a future. Other RPC calls block their callers. Keep the executor running and alive through all requests. Copies of the client can issue concurrent calls. Responses are matched to requests, not submission order. Await a prerequisite before issuing a dependent command. Separate CLI invocations use separate connections.
- Rebuild clients and providers together. The control protocol revision is `2026122101`. A version mismatch raises `control::error::ProtocolVersionMismatch`.

`service::Results` provides `at (path)`, `for_each()` and `success()`. Use `visit()` on each `service::Result`, then on a failure category to inspect the concrete error. `type()` supplies the JSON discriminator and `reason()` supplies readable text. Context is owned. Diagnostics retain nested exception text and, for a captured system error, the native category and number.

Catch `service::Error` for service errors or `tiered_storage::Error` for the shared service, configuration and control boundary. The categories under `service::error` are `Invalid`, `Conflict`, `Unavailable` and `Failed`. Empty and duplicate batches are invalid. Ordinary batch failures are returned as values, not thrown. In-process `finalize()` throws `service::error::failed::Unbacked` with `paths()` for unbacked artifacts or `service::error::unavailable::Aborted` after abort. Argument, allocation, filesystem and serialization exceptions need not derive from these domain errors.
