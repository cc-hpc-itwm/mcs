// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <asio/awaitable.hpp>
#include <chrono>
#include <mcs/tiered_storage/Configuration.hpp>
#include <mcs/tiered_storage/service/Artifacts.hpp>
#include <mcs/tiered_storage/service/Paths.hpp>
#include <mcs/tiered_storage/service/Results.hpp>
#include <mcs/tiered_storage/service/wait/CancellationResult.hpp>
#include <mcs/tiered_storage/service/wait/CorrelationID.hpp>
#include <mcs/tiered_storage/service/wait/ID.hpp>
#include <mcs/tiered_storage/service/wait/Status.hpp>
#include <memory>
#include <vector>

namespace mcs::tiered_storage
{
  // Coordinates local artifacts and their copies in the shared
  // backing directory, exporting persistent artifacts and importing
  // them on demand. Artifact paths must not contain ".." components.
  // Hard-linked regular files are independent artifacts by path.
  // Keep data immutable through all aliases. Transfers do not
  // preserve aliases, and removal only unlinks managed names.
  //
  struct Service
  {
    // Configuration checks the roots for overlap. Keep them disjoint
    // and stable from configuration construction through shutdown.
    //
    [[nodiscard]] explicit Service (Configuration);

    // Register locally produced artifacts and start exporting
    // persistent artifacts.
    //
    // With retry=true, only existing persistent artifacts with the
    // same persistence are accepted. Failed exports are scheduled
    // again. Pending or completed exports are not duplicated.
    // Retries remain allowed after finalize(), but not after abort().
    // Success acknowledges scheduling, not completed export.
    //
    [[nodiscard]] auto produced
      ( service::Artifacts const&
      , bool retry = false
      ) -> service::Results
      ;

    // Remove local artifacts. Persistent artifacts are exported
    // before removal. Temporary artifacts are deleted.
    // Retry removal after correcting a transient removal error.
    // An export failure instead requires produced(..., true).
    //
    [[nodiscard]] auto evict
      ( service::Paths const&
      ) -> service::Results
      ;

    // Permanently release registered artifacts, including their
    // shared backing copies. Coordinate consumers and transfers on
    // other nodes first. Retry partial removals with forget, even
    // after finalize().
    //
    [[nodiscard]] auto forget (service::Paths const&) -> service::Results;

    // Asynchronously wait for artifacts to become available locally.
    // Persistent artifacts are imported from the backing directory
    // when needed. One deadline in the service coroutine caps polling
    // delays for the batch. It cannot interrupt filesystem operations.
    // Even a zero timeout checks availability and may admit imports.
    // milliseconds::max() means no deadline. The awaitable throws
    // std::invalid_argument for negative or unrepresentable finite
    // timeouts. The artifact batch is copied before this function
    // returns. A timeout does not cancel queued or running
    // imports. After an import error is returned and its cause
    // corrected, another wait can schedule a fresh import. A recorded
    // error may be returned before a fresh attempt.
    //
    // Keep this service alive from creation of the awaitable until
    // the wait completes or is fully destroyed, including any
    // cancellation cleanup. Run the Asio execution context used for
    // the wait so it can make progress, and keep it alive until the
    // operation and its completion handling finish.
    //
    // abort() requests pending waits to finish, but neither abort()
    // nor finalize() waits for their coroutines to complete. Continue
    // running the context and join the waits before destroying the
    // service.
    //
    [[nodiscard]] auto wait
      ( service::Artifacts const&
      , service::wait::CorrelationID
      , std::chrono::milliseconds
      ) -> asio::awaitable<service::Results>
      ;

    // Snapshot live waits without inspecting storage. Correlation IDs
    // are labels, not cancellation keys.
    //
    [[nodiscard]] auto list_wait
      (
      ) const -> std::vector<service::wait::Status>
      ;

    // Cancel unresolved artifacts in one wait, preserving its
    // completed results. Already admitted transfers and other waits
    // are unaffected.
    //
    [[nodiscard]] auto cancel
      ( service::wait::ID const&
      ) -> service::wait::CancellationResult
      ;

    // Return recorded states using the requested absolute paths.
    // Do not import artifacts or verify that recorded copies exist.
    //
    [[nodiscard]] auto status
      ( service::Paths const&
      ) const -> service::Results
      ;

    // Snapshot the local catalog, including released artifacts, using
    // each artifact's first recorded absolute path. Does not inspect
    // either filesystem. Available after finalize() and abort().
    //
    [[nodiscard]] auto list() const -> service::Results;

    // Close production admission, drain admitted work and check the
    // recorded export states. Do not recheck or sync backing files.
    // Throws service::error::failed::Unbacked for outstanding exports
    // or service::error::unavailable::Aborted after abort().
    // Admission stays closed on failure. Retry existing failed exports
    // with produced(..., true), then call finalize() again.
    //
    auto finalize() -> void;

    // Discard queued work, make pending waits unavailable, and wait
    // for running transfers and admitted production batches without
    // throwing. Concurrent calls all wait for shutdown completion.
    //
    auto abort() noexcept -> void;

    Service (Service const&) = delete;
    Service (Service&&) = delete;
    auto operator= (Service const&) -> Service& = delete;
    auto operator= (Service&&) -> Service& = delete;

    // Abort outstanding work and stop the service.
    //
    ~Service() noexcept;

  private:
    struct Implementation;
    std::unique_ptr<Implementation> _implementation;
  };
}
