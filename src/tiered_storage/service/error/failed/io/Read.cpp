// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <filesystem>
#include <mcs/serialization/STD/filesystem/path.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Read.hpp>
#include <utility>

namespace mcs::tiered_storage::service::error::failed::io
{
  Read::Read
    ( artifact::Path path
    , std::filesystem::path location
    , Diagnostic diagnostic
    )
      : error::failed::IO
        { "reading"
        , std::move (path)
        , std::move (location)
        , std::move (diagnostic)
        }
  {}
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::failed::io::Read>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return Implementation<tiered_storage::service::error::failed::IO>::output
      ( archive
      , value
      );
  }

  auto Implementation<tiered_storage::service::error::failed::io::Read>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type
      { load<tiered_storage::artifact::Path> (archive)
      , load<std::filesystem::path> (archive)
      , load<tiered_storage::service::error::Diagnostic> (archive)
      };
  }
}
