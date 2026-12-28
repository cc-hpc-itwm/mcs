// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Closed.hpp>
#include <tuple>

namespace mcs::tiered_storage::service::error::unavailable
{
  Closed::Closed()
    : Unavailable {"service no longer accepts produced artifacts"}
  {}
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::unavailable::Closed>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    std::ignore = value;

    return archive;
  }

  auto Implementation<tiered_storage::service::error::unavailable::Closed>::input
    ( IArchive& archive
    ) -> Type
  {
    std::ignore = archive;

    return Type{};
  }
}
