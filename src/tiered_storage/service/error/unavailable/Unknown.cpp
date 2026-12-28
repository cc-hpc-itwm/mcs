// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Unknown.hpp>
#include <service/error/FMT/Path.hpp>

namespace mcs::tiered_storage::service::error::unavailable
{
  Unknown::Unknown (artifact::Path path)
    : error::Artifact<Unavailable>
      { path
      , fmt::format ("unknown artifact '{}'", error::FMT::Path {path})
      }
  {}
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::unavailable::Unknown>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.path());
  }

  auto Implementation<tiered_storage::service::error::unavailable::Unknown>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<tiered_storage::artifact::Path> (archive)};
  }
}
