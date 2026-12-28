// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  struct Symlink
  {
  private:
    Symlink() = default;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Symlink>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::invalid::validation::Symlink
      >
    {
      using Type
        = tiered_storage::service::error::invalid::validation::Symlink;

      [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
      [[nodiscard]] static auto input (IArchive&) -> Type;
    };
}
