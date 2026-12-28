// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>

namespace mcs::tiered_storage::service::result
{
  // The artifact was not locally available when the batch wait
  // expired.
  //
  struct TimedOut
  {
  private:
    TimedOut() = default;

    friend struct service::detail::ResultFactory;
    friend struct serialization::Implementation<TimedOut>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::result::TimedOut>
    {
      using Type = tiered_storage::service::result::TimedOut;

      static auto output (OArchive&, Type const&) -> OArchive&;
      static auto input (IArchive&) -> Type;
    };
}
