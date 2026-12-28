// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/Service.hpp>

namespace mcs::tiered_storage::control::detail::command::artifact
{
  struct Status
  {
    using Response = tiered_storage::service::Results;

    tiered_storage::service::Paths paths;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::control::detail::command::artifact::Status
      >
  {
    using Type = tiered_storage::control::detail::command::artifact::Status;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
