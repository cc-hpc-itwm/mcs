// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <filesystem>
#include <fmt/format.h>
#include <mcs/serialization/STD/filesystem/path.hpp>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/failed/IO.hpp>
#include <service/error/FMT/Diagnostic.hpp>
#include <service/error/FMT/Path.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service::error::failed
{
  IO::IO
    ( std::string operation
    , artifact::Path path
    , std::filesystem::path location
    , Diagnostic diagnostic
    )
      : error::Artifact<Failed>
        { path
        , fmt::format
          ( "{} artifact '{}' failed at '{}': {}"
          , operation
          , error::FMT::Path {path}
          , location.string()
          , error::FMT::Diagnostic {diagnostic}
          )
        }
      , _location {std::move (location)}
      , _diagnostic {std::move (diagnostic)}
  {}

  auto IO::location() const noexcept -> std::filesystem::path const&
  {
    return _location;
  }

  auto IO::diagnostic() const noexcept -> Diagnostic const&
  {
    return _diagnostic;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::failed::IO>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());
    save (archive, value.location());

    return save (archive, value.diagnostic());
  }
}
