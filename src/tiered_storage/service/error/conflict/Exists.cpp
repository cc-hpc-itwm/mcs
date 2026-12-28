// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <filesystem>
#include <fmt/format.h>
#include <mcs/serialization/STD/filesystem/path.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/conflict/Exists.hpp>
#include <service/error/FMT/Path.hpp>
#include <utility>

namespace mcs::tiered_storage::service::error::conflict
{
  Exists::Exists (artifact::Path path, std::filesystem::path location)
    : error::Artifact<Conflict>
      { path
      , fmt::format
        ( "artifact '{}' already exists at '{}'"
        , error::FMT::Path {path}
        , location.string()
        )
      }
    , _location {std::move (location)}
  {}

  auto Exists::location() const noexcept -> std::filesystem::path const&
  {
    return _location;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::conflict::Exists>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());

    return save (archive, value.location());
  }

  auto Implementation<tiered_storage::service::error::conflict::Exists>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type
      { load<tiered_storage::artifact::Path> (archive)
      , load<std::filesystem::path> (archive)
      };
  }
}
