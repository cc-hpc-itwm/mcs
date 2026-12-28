# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

set -euo pipefail

provider="${1}"
control="${2}"
temporary="$(mktemp -d /tmp/MCSTieredDirectory.XXXXXX)"
local_directory="${temporary}/local"
backing="${local_directory}-backing"
control_path="${temporary}/control"
process_identifier=""
wait_identifier=""
mkdir "${local_directory}" "${backing}"

report_failure()
{
  printf 'Directory provider check failed at line %s (%s): %s\n' \
    "$1" "$2" "$3" >&2
  if [[ -s "${temporary}/error" ]]
  then
    printf 'Diagnostic:\n%s\n' "$(< "${temporary}/error")" >&2
  fi
  if [[ -s "${temporary}/wait" ]]
  then
    printf 'Wait result:\n%s\n' "$(< "${temporary}/wait")" >&2
  fi
}
trap 'report_failure "$LINENO" "$?" "$BASH_COMMAND"' ERR

cleanup()
{
  if [[ -n "${process_identifier}" ]]
  then
    kill -TERM "${process_identifier}" 2> /dev/null || true
    wait "${process_identifier}" 2> /dev/null || true
  fi
  if [[ -n "${wait_identifier}" ]]
  then
    kill -TERM "${wait_identifier}" 2> /dev/null || true
    wait "${wait_identifier}" 2> /dev/null || true
  fi
  rm -f "${control_path}/socket" "${control_path}/PID"
  rm -f "${control_path}/sentinel"
  rmdir "${control_path}" 2> /dev/null || true
  rm -f "${local_directory}/data" "${local_directory}/scratch" \
    "${local_directory}/.sentinel" \
    "${local_directory}/abandoned" "${backing}/abandoned" \
    "${backing}/data" "${backing}/sentinel" \
    "${temporary}/error" "${temporary}/wait" \
    "${temporary}/invalid-path-output" \
    "${temporary}/invalid-path-error" "${temporary}/listing-error" \
    "${temporary}/local-alias" "${temporary}/dangling"
  rmdir "${local_directory}/nested" 2> /dev/null || true
  rmdir "${local_directory}" "${backing}" "${temporary}"
}
trap cleanup EXIT

wait_for_removal()
{
  for attempt in {1..300}
  do
    if [[ ! -e "${control_path}" ]]
    then
      return
    fi
    sleep 0.01
  done
  printf 'control directory was not removed\n' >&2
  return 1
}

timeout -k 2 10 "${provider}" \
  --local-directory "${local_directory}" --backing "${backing}" \
  --control-path "${control_path}" \
  --mcs-backing-poll-milliseconds 17 \
  --mcs-transfer-buffer-bytes 7 \
  --mcs-export-worker-count 2 --mcs-export-queue-capacity 1 \
  --mcs-import-worker-count 3 --mcs-import-queue-capacity 2
test -S "${control_path}/socket"
test -f "${control_path}/PID"
process_identifier="$(< "${control_path}/PID")"
[[ "${process_identifier}" =~ ^[1-9][0-9]*$ ]]
kill -0 "${process_identifier}"
[[ "/proc/${process_identifier}/exe" -ef "${provider}" ]]
test "$(stat -c %a "${control_path}")" = 700
test "$(stat -c %a "${control_path}/socket")" = 600

printf 'persistent data\n' > "${local_directory}/data"
chmod 0700 "${local_directory}/data"
timeout -k 2 10 "${control}" artifact produced \
  --control-path "${control_path}" \
  --path-persistence "${local_directory}/data persistent"
evicted="$(timeout -k 2 10 "${control}" artifact evict \
  --control-path "${control_path}" --path "${local_directory}/data" \
  --output json)"
grep -q '"state":"backing_only"' <<< "${evicted}"
test ! -e "${local_directory}/data"
test "$(stat -c %a "${backing}/data")" = 700

printf 'temporary data\n' > "${local_directory}/scratch"
timeout -k 2 10 "${control}" artifact produced \
  --control-path "${control_path}" \
  --path-persistence "${local_directory}/scratch temporary"
evicted="$(timeout -k 2 10 "${control}" artifact evict \
  --control-path "${control_path}" --path "${local_directory}/scratch" \
  --output json)"
grep -q '"state":"released"' <<< "${evicted}"
test ! -e "${local_directory}/scratch"
test ! -e "${backing}/scratch"
timeout -k 2 10 "${control}" wait start \
  --control-path "${control_path}" \
  --path-persistence "${local_directory}/data persistent" \
  --timeout-milliseconds 5000
cmp "${local_directory}/data" "${backing}/data"
status="$(timeout -k 2 10 "${control}" artifact status \
  --control-path "${control_path}" --path "${local_directory}/data" \
  --output json)"
grep -q '"state":' <<< "${status}"
timeout -k 2 10 "${control}" service finalize \
  --control-path "${control_path}"
kill -TERM "${process_identifier}"
wait_for_removal
process_identifier=""

if timeout -k 2 10 "${provider}" \
  --local-directory "${local_directory}" --backing "${backing}" \
  --control-path "${control_path}" > "${temporary}/error" 2>&1
then
  printf 'startup accepted a non-empty local directory\n' >&2
  exit 1
fi
grep -Fq "local directory is not empty: \"${local_directory}\"" \
  "${temporary}/error"
cmp "${local_directory}/data" "${backing}/data"
test ! -e "${control_path}"
rm "${local_directory}/data"

for entry in hidden directory
do
  case "${entry}" in
    hidden) printf 'keep\n' > "${local_directory}/.sentinel" ;;
    directory) mkdir "${local_directory}/nested" ;;
  esac
  if timeout -k 2 10 "${provider}" --mcs-daemon-foreground \
    --local-directory "${local_directory}" --backing "${backing}" \
    --control-path "${control_path}" > "${temporary}/error" 2>&1
  then
    printf 'startup accepted a local directory containing %s\n' \
      "${entry}" >&2
    exit 1
  fi
  grep -Fq "local directory is not empty: \"${local_directory}\"" \
    "${temporary}/error"
  test ! -e "${control_path}"
  case "${entry}" in
    hidden)
      test "$(< "${local_directory}/.sentinel")" = keep
      rm "${local_directory}/.sentinel"
      ;;
    directory)
      test -d "${local_directory}/nested"
      rmdir "${local_directory}/nested"
      ;;
  esac
done

"${provider}" --mcs-daemon-foreground \
  --local-directory "${local_directory}" --backing "${backing}" \
  --control-path "${control_path}" > "${temporary}/error" 2>&1 &
process_identifier="$!"
for attempt in {1..300}
do
  [[ -S "${control_path}/socket" && -f "${control_path}/PID" ]] && break
  kill -0 "${process_identifier}"
  sleep 0.01
done
test "$(< "${control_path}/PID")" = "${process_identifier}"
listed="$(timeout -k 2 10 "${control}" artifact list \
  --control-path "${control_path}" --output json)"
test "${listed}" = '[]'

"${control}" wait start --control-path "${control_path}" \
  --path-persistence "${local_directory}/abandoned persistent" \
  --correlation-id 'workflow "42"' > "${temporary}/wait" 2>&1 &
wait_identifier="$!"
for attempt in {1..300}
do
  listed="$(timeout -k 2 10 "${control}" wait list \
    --control-path "${control_path}" --output json)"
  [[ "${listed}" != '[]' ]] && break
  kill -0 "${wait_identifier}"
  sleep 0.01
done
grep -Fq '"correlation_id":"workflow \"42\""' <<< "${listed}"
grep -Fq '"timeout_ms":null,"requested_count":1' <<< "${listed}"
grep -Fq "\"path\":\"${local_directory}/abandoned\"" <<< "${listed}"
wait_id="$(sed -n 's/.*"wait_id":"\([^"]*\)".*/\1/p' <<< "${listed}")"
test -n "${wait_id}"

kill -KILL "${wait_identifier}"
if wait "${wait_identifier}" 2> /dev/null
then
  printf 'killed wait client unexpectedly succeeded\n' >&2
  exit 1
fi
wait_identifier=""
listed="$(timeout -k 2 10 "${control}" wait list \
  --control-path "${control_path}" --output json)"
grep -Fq "\"wait_id\":\"${wait_id}\"" <<< "${listed}"
cancelled="$(timeout -k 2 10 "${control}" wait cancel \
  --control-path "${control_path}" --wait-id "${wait_id}" --output json)"
test "${cancelled}" = "{\"wait_id\":\"${wait_id}\",\"outcome\":\"requested\"}"
for attempt in {1..300}
do
  listed="$(timeout -k 2 10 "${control}" wait list \
    --control-path "${control_path}" --output json)"
  [[ "${listed}" == '[]' ]] && break
  sleep 0.01
done
test "${listed}" = '[]'
printf 'available after cancellation\n' > "${backing}/abandoned"
timeout -k 2 10 "${control}" wait start --control-path "${control_path}" \
  --path-persistence "${local_directory}/missing persistent" \
  --timeout-milliseconds 500 --output json > "${temporary}/wait" 2>&1 &&
  exit 1
grep -Fq '"timed_out"' "${temporary}/wait"
test ! -e "${local_directory}/abandoned"
timeout -k 2 10 "${control}" wait start --control-path "${control_path}" \
  --path-persistence "${local_directory}/abandoned persistent" \
  --timeout-milliseconds 5000
test "$(< "${local_directory}/abandoned")" = 'available after cancellation'
timeout -k 2 10 "${control}" artifact forget \
  --control-path "${control_path}" --path "${local_directory}/abandoned"

timeout -k 2 10 "${control}" wait start \
  --control-path "${control_path}" \
  --path-persistence "${local_directory}/data persistent" \
  --timeout-milliseconds 5000
forgotten="$(timeout -k 2 10 "${control}" artifact forget \
  --control-path "${control_path}" --path "${local_directory}/data" \
  --output json)"
grep -q '"state":"released"' <<< "${forgotten}"
grep -q '"persistence":"persistent"' <<< "${forgotten}"
test ! -e "${local_directory}/data"
test ! -e "${backing}/data"
timeout -k 2 10 "${control}" artifact forget \
  --control-path "${control_path}" --path "${local_directory}/data"
listed="$(timeout -k 2 10 "${control}" artifact list \
  --control-path "${control_path}" --output json)"
[[ "${listed}" == *"${forgotten:1:-1}"* ]]
if mixed="$(timeout -k 2 10 "${control}" artifact forget \
  --control-path "${control_path}" --path "${local_directory}/data" \
  --path "${local_directory}/unknown" --output json)"
then
  printf 'forget unexpectedly accepted an unknown artifact\n' >&2
  exit 1
fi
grep -q '"state":"released"' <<< "${mixed}"
grep -q '"unknown":{}' <<< "${mixed}"

timeout -k 2 10 "${control}" wait start \
  --control-path "${control_path}" \
  --path-persistence "${local_directory}/missing persistent" \
  --timeout-milliseconds 30000 --output json > "${temporary}/wait" 2>&1 &
wait_identifier="$!"
sleep 0.1
kill -0 "${wait_identifier}"
timeout -k 2 10 "${control}" service abort \
  --control-path "${control_path}"
if wait "${wait_identifier}"
then
  printf 'wait unexpectedly succeeded after abort\n' >&2
  exit 1
fi
wait_identifier=""
grep -q 'service_aborted' "${temporary}/wait"
kill -INT "${process_identifier}"
wait "${process_identifier}"
process_identifier=""
wait_for_removal

"${provider}" --mcs-daemon-foreground \
  --local-directory "${local_directory}" --backing "${backing}" \
  --control-path "${control_path}" > "${temporary}/error" 2>&1 &
process_identifier="$!"
for attempt in {1..300}
do
  [[ -S "${control_path}/socket" && -f "${control_path}/PID" ]] && break
  kill -0 "${process_identifier}"
  sleep 0.01
done
test "$(< "${control_path}/PID")" = "${process_identifier}"
# uutils timeout rejects non-UTF-8 arguments before starting the client.
if timeout -k 2 10 bash -c '
  printf -v invalid_utf8_path "%s/missing-\xff" "$3"
  exec "$1" wait start --control-path "$2" \
    --path-persistence "${invalid_utf8_path} persistent" \
    --timeout-milliseconds 30000
' bash "${control}" "${control_path}" "${local_directory}" \
  > "${temporary}/invalid-path-output" \
  2> "${temporary}/invalid-path-error"
then
  printf 'wait accepted an artifact path with invalid UTF-8\n' >&2
  exit 1
fi
test ! -s "${temporary}/invalid-path-output"
grep -Fq 'tiered-storage paths must contain valid UTF-8' \
  "${temporary}/invalid-path-error"
listed="$(timeout -k 2 10 "${control}" wait list \
  --control-path "${control_path}")"
test "${listed}" = 'No pending waits.'

valid_utf8_path="${local_directory}/"$'missing-\xc3\xa4'
timeout -k 2 10 "${control}" wait start \
  --control-path "${control_path}" \
  --path-persistence "${valid_utf8_path} persistent" \
  --timeout-milliseconds 30000 > "${temporary}/wait" 2>&1 &
wait_identifier="$!"
for attempt in {1..300}
do
  listed="$(timeout -k 2 10 "${control}" wait list \
    --control-path "${control_path}")"
  [[ "${listed}" != 'No pending waits.' ]] && break
  kill -0 "${wait_identifier}"
  sleep 0.01
done
LC_ALL=C grep -Fq "${valid_utf8_path}" <<< "${listed}"
listed_json="$(timeout -k 2 10 "${control}" wait list \
  --control-path "${control_path}" --output json)"
LC_ALL=C grep -Fq "\"path\":\"${valid_utf8_path}\"" <<< "${listed_json}"
grep -Fq '"correlation_id":"default"' <<< "${listed_json}"
if cancelled="$(timeout -k 2 10 "${control}" wait cancel \
  --control-path "${control_path}" --wait-id "${wait_id}" --output json)"
then
  printf 'stale wait ID unexpectedly accepted after restart\n' >&2
  exit 1
fi
grep -Fq '"outcome":"not_pending"' <<< "${cancelled}"
kill -TERM "${process_identifier}"
wait "${process_identifier}"
process_identifier=""
if wait "${wait_identifier}"
then
  printf 'wait unexpectedly succeeded during shutdown\n' >&2
  exit 1
else
  wait_status="$?"
fi
wait_identifier=""
test "${wait_status}" != 124
wait_for_removal

mkdir "${control_path}"
printf 'keep\n' > "${control_path}/sentinel"
if timeout -k 2 10 "${provider}" \
  --local-directory "${local_directory}" --backing "${backing}" \
  --control-path "${control_path}" > "${temporary}/error" 2>&1
then
  printf 'startup accepted an existing control directory\n' >&2
  exit 1
fi
grep -q 'already exists' "${temporary}/error"
test "$(< "${control_path}/sentinel")" = keep
rm "${control_path}/sentinel"
rmdir "${control_path}"

ln -s "${local_directory}" "${temporary}/local-alias"
ln -s "${temporary}/absent" "${temporary}/dangling"
printf 'keep\n' > "${backing}/sentinel"
for scenario in missing-local missing-backing equal local-in-backing \
  backing-in-local alias control-equals-local control-equals-backing \
  control-in-local control-in-backing local-in-control backing-in-control \
  both-in-control control-via-alias dangling-control
do
  local_argument="${local_directory}"
  backing_argument="${backing}"
  control_argument="${control_path}"
  expected='Directories must be pairwise disjoint:'
  case "${scenario}" in
    missing-local)
      local_argument="${temporary}/missing"
      expected="local directory is not a directory: \"${local_argument}\"" ;;
    missing-backing)
      backing_argument="${temporary}/missing"
      expected="backing is not a directory: \"${backing_argument}\"" ;;
    equal) backing_argument="${local_directory}" ;;
    local-in-backing) local_argument="${backing}/nested" ;;
    backing-in-local) backing_argument="${local_directory}/nested" ;;
    alias) backing_argument="${temporary}/local-alias" ;;
    control-equals-local) control_argument="${local_directory}" ;;
    control-in-local) control_argument="${local_directory}/new/control" ;;
    control-via-alias) control_argument="${temporary}/local-alias/control" ;;
    local-in-control)
      control_argument="${local_directory}"
      local_argument="${control_argument}/nested" ;;
    control-equals-backing) control_argument="${backing}" ;;
    control-in-backing) control_argument="${backing}/control" ;;
    backing-in-control)
      control_argument="${backing}"
      backing_argument="${control_argument}/nested" ;;
    both-in-control) control_argument="${temporary}" ;;
    dangling-control)
      control_argument="${temporary}/dangling/control"
      expected="${temporary}/dangling" ;;
  esac
  before="$(find "${temporary}" ! -name error -print | sort)"
  if timeout -k 2 10 "${provider}" \
    --local-directory "${local_argument}" --backing "${backing_argument}" \
    --control-path "${control_argument}" \
    > "${temporary}/error" 2>&1
  then
    printf 'startup unexpectedly succeeded: %s\n' "${scenario}" >&2
    exit 1
  fi
  grep -Fq -- "${expected}" "${temporary}/error"
  after="$(find "${temporary}" ! -name error -print | sort)"
  test "${after}" = "${before}"
  test "$(< "${backing}/sentinel")" = keep
done

for option in \
  --mcs-backing-poll-milliseconds --mcs-transfer-buffer-bytes \
  --mcs-export-worker-count --mcs-export-queue-capacity \
  --mcs-import-worker-count --mcs-import-queue-capacity
do
  for value in invalid 0
  do
    if timeout -k 2 10 "${provider}" \
      --local-directory "${local_directory}" --backing "${backing}" \
      --control-path "${control_path}" "${option}" "${value}" \
      > "${temporary}/error" 2>&1
    then
      printf 'startup accepted %s=%s\n' "${option}" "${value}" >&2
      exit 1
    fi
    if [[ "${value}" = invalid ]]
    then
      expected="${option} requires a positive integer"
    else
      case "${option}" in
        --mcs-backing-poll-milliseconds)
          expected='backing poll interval must be positive' ;;
        --mcs-transfer-buffer-bytes)
          expected='transfer buffer size must be positive' ;;
        --mcs-*-worker-count)
          expected='work queue thread count must be positive' ;;
        --mcs-*-queue-capacity)
          expected='work queue maximum queued elements must be positive' ;;
      esac
    fi
    grep -Fq -- "${expected}" "${temporary}/error"
    test ! -e "${control_path}"
  done
done
