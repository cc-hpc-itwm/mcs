// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>
#include <cstddef>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/service/wait/CorrelationID.hpp>
#include <mcs/tiered_storage/service/wait/ID.hpp>
#include <optional>
#include <unordered_map>

namespace mcs::tiered_storage::service::wait
{
  struct Status
  {
    using Pending = std::unordered_map<artifact::Path, artifact::Persistence>;

    Status
      ( ID
      , CorrelationID
      , std::chrono::milliseconds elapsed
      , std::optional<std::chrono::milliseconds> timeout
      , std::size_t requested_count
      , Pending
      );

    [[nodiscard]] auto id() const noexcept -> ID const&;
    [[nodiscard]] auto correlation_id() const noexcept -> CorrelationID const&;
    [[nodiscard]] auto elapsed() const noexcept -> std::chrono::milliseconds;
    [[nodiscard]] auto timeout() const noexcept -> std::optional<std::chrono::milliseconds>;
    [[nodiscard]] auto requested_count() const noexcept -> std::size_t;
    [[nodiscard]] auto pending() const noexcept -> Pending const&;

  private:
    ID _id;
    CorrelationID _correlation_id;
    std::chrono::milliseconds _elapsed;
    std::optional<std::chrono::milliseconds> _timeout;
    std::size_t _requested_count;
    Pending _pending;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::wait::Status>
  {
    using Type = tiered_storage::service::wait::Status;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
