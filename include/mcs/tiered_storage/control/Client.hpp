// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>
#include <future>
#include <mcs/rpc/Client.hpp>
#include <mcs/rpc/access_policy/Concurrent.hpp>
#include <mcs/tiered_storage/control/detail/Dispatcher.hpp>
#include <mcs/tiered_storage/service/Artifacts.hpp>
#include <mcs/tiered_storage/service/Paths.hpp>
#include <mcs/tiered_storage/service/Results.hpp>
#include <mcs/tiered_storage/service/wait/CancellationResult.hpp>
#include <mcs/tiered_storage/service/wait/CorrelationID.hpp>
#include <mcs/tiered_storage/service/wait/ID.hpp>
#include <mcs/tiered_storage/service/wait/Status.hpp>
#include <mcs/util/ASIO/Connectable.hpp>
#include <vector>

namespace mcs::tiered_storage::control
{
  // RPC control client for a tiered-storage service. Uses the
  // Concurrent RPC policy: calls may overlap, including through
  // copies sharing the connection. Responses may arrive out of
  // request order and are matched to their originating calls. Wait
  // for completion before submitting an operation that depends on an
  // earlier one.
  //
  template<rpc::is_protocol Protocol>
    struct Client
  {
    // Connect and check the provider's control protocol version. The
    // executor's execution context must be running and outlive this
    // client and any outstanding requests. Throws
    // error::ProtocolVersionMismatch if versions differ.
    //
    template<typename Executor>
      [[nodiscard]] Client
        ( Executor&
        , util::ASIO::Connectable<Protocol>
        )
        ;

  private:
    using Connection = typename detail::Dispatcher::template ClientType
      < Protocol
      , rpc::access_policy::Concurrent
      >;

  public:
    struct Artifact
    {
      // Register locally produced artifacts with their persistence
      // policies. Persistent artifacts are queued for export to
      // backing storage.
      // With retry=true, retry exports of existing persistent
      // artifacts. This is allowed after finalize(), but not after
      // abort(). Success acknowledges scheduling, not completed
      // export.
      //
      [[nodiscard]] auto produced
        ( service::Artifacts
        , bool retry = false
        ) const -> service::Results
        ;

      // Remove local artifacts, exporting persistent data first.
      // Temporary artifacts are deleted without a backing copy.
      //
      [[nodiscard]] auto evict
        ( service::Paths
        ) const -> service::Results
        ;

      // Permanently remove registered local and shared backing
      // copies. Coordinate other nodes first. Repeating forget is
      // safe.
      //
      [[nodiscard]] auto forget (service::Paths) const -> service::Results;

      // Query the state of each location without importing its data.
      //
      [[nodiscard]] auto status
        ( service::Paths
        ) const -> service::Results
        ;

      // Snapshot the provider's local catalog without inspecting
      // either filesystem. Includes released artifacts.
      //
      [[nodiscard]] auto list() const -> service::Results;

    private:
      explicit Artifact (Connection);

      Connection _client;

      friend struct Client;
    };

    struct Wait
    {
      // Request local availability without waiting for remote
      // completion. Persistent artifacts are imported from backing
      // storage as needed. The batch deadline caps polling delays on
      // the service, not RPC latency or synchronous filesystem work.
      // Timeout does not cancel an import. After correcting an import
      // error, call start again. A recorded error may be returned
      // before a later call schedules a fresh import.
      // Disconnection does not cancel the wait. Use a finite timeout
      // or explicitly cancel it by ID.
      //
      [[nodiscard]] auto start
        ( service::Artifacts
        , service::wait::CorrelationID
        , std::chrono::milliseconds
        ) const -> std::future<service::Results>
        ;

      // Snapshot pending waits on the connected service.
      //
      [[nodiscard]] auto list() const -> std::vector<service::wait::Status>;

      // Request cancellation of a pending wait, not its transfers.
      //
      [[nodiscard]] auto cancel
        ( service::wait::ID
        ) const -> service::wait::CancellationResult
        ;

    private:
      explicit Wait (Connection);

      Connection _client;

      friend struct Client;
    };

    struct Service
    {
      // Close production admission, drain admitted work and check
      // recorded export states. This is not a crash-durability barrier.
      // RPC reports finalization errors as text, not typed batch results.
      //
      auto finalize() const -> void;

      // Discard queued work and wait for the remote abort to complete.
      // The provider stays reachable. RPC failures may throw.
      //
      auto abort() const -> void;

    private:
      explicit Service (Connection);

      Connection _client;

      friend struct Client;
    };

    [[nodiscard]] auto artifact() const -> Artifact;
    [[nodiscard]] auto wait() const -> Wait;
    [[nodiscard]] auto service() const -> Service;

  private:
    Connection _client;
  };
}

#include "detail/Client.ipp"
