// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <filesystem>
#include <mcs/serialization/STD/filesystem/path.hpp>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Remove.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service::error::failed::io
{
  Remove::Remove
    ( artifact::Path path
    , std::filesystem::path location
    , Diagnostic diagnostic
    )
      : error::failed::IO
        { "removing"
        , std::move (path)
        , std::move (location)
        , std::move (diagnostic)
        }
  {}

  auto Remove::reason() const noexcept -> std::string const&
  {
    return diagnostic().message();
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::failed::io::Remove>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return Implementation<tiered_storage::service::error::failed::IO>::output
      ( archive
      , value
      );
  }

  auto Implementation<tiered_storage::service::error::failed::io::Remove>::input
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
