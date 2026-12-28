// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/wait/CancellationResult.hpp>
#include <mcs/tiered_storage/service/wait/ID.hpp>

namespace mcs::tiered_storage::control::detail::command::wait
{
  struct Cancel
  {
    using Response = tiered_storage::service::wait::CancellationResult;

    tiered_storage::service::wait::ID id;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::control::detail::command::wait::Cancel
      >
  {
    using Type = tiered_storage::control::detail::command::wait::Cancel;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
