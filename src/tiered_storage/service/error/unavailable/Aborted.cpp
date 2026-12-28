// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Aborted.hpp>
#include <tuple>

namespace mcs::tiered_storage::service::error::unavailable
{
  Aborted::Aborted()
    : Unavailable {"service was aborted"}
  {}
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::unavailable::Aborted>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    std::ignore = value;

    return archive;
  }

  auto Implementation<tiered_storage::service::error::unavailable::Aborted>::input
    ( IArchive& archive
    ) -> Type
  {
    std::ignore = archive;

    return Type{};
  }
}
