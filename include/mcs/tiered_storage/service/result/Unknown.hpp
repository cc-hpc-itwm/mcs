// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>

namespace mcs::tiered_storage::service::result
{
  struct Unknown
  {
  private:
    Unknown() = default;

    friend struct service::detail::ResultFactory;
    friend struct serialization::Implementation<Unknown>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::result::Unknown>
    {
      using Type = tiered_storage::service::result::Unknown;

      static auto output (OArchive&, Type const&) -> OArchive&;
      static auto input (IArchive&) -> Type;
    };
}
