// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/Artifacts.hpp>
#include <mcs/tiered_storage/service/Results.hpp>
#include <mcs/tiered_storage/service/wait/CorrelationID.hpp>

namespace mcs::tiered_storage::control::detail::command::wait
{
  struct Start
  {
    using Response = tiered_storage::service::Results;

    tiered_storage::service::Artifacts artifacts;
    tiered_storage::service::wait::CorrelationID correlation_id;
    std::chrono::milliseconds timeout;
  };

  [[nodiscard]] auto make_start
    ( tiered_storage::service::Artifacts
    , tiered_storage::service::wait::CorrelationID
    , std::chrono::milliseconds
    ) -> Start
    ;
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::control::detail::command::wait::Start
      >
  {
    using Type = tiered_storage::control::detail::command::wait::Start;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
