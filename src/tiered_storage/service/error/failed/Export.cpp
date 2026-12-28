// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/failed/Export.hpp>
#include <service/error/FMT/Path.hpp>

namespace mcs::tiered_storage::service::error::failed
{
  Export::Export (artifact::Path path)
    : error::Artifact<Failed>
      { path
      , fmt::format ("exporting artifact '{}' failed", error::FMT::Path {path})
      }
  {}
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::failed::Export>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.path());
  }

  auto Implementation<tiered_storage::service::error::failed::Export>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<tiered_storage::artifact::Path> (archive)};
  }
}
