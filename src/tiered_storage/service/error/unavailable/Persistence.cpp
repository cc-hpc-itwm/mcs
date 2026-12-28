// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Persistence.hpp>
#include <service/error/FMT/Path.hpp>

namespace mcs::tiered_storage::service::error::unavailable
{
  Persistence::Persistence
    ( artifact::Path path
    , artifact::Persistence existing
    , artifact::Persistence requested
    )
      : error::Artifact<Unavailable>
        { path
        , fmt::format
          ( "artifact '{}' persistence mismatch: existing={}, requested={}"
          , error::FMT::Path {path}
          , existing
          , requested
          )
        }
      , _existing {existing}
      , _requested {requested}
  {}

  auto Persistence::existing() const noexcept -> artifact::Persistence const&
  {
    return _existing;
  }

  auto Persistence::requested() const noexcept -> artifact::Persistence const&
  {
    return _requested;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::unavailable::Persistence>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());
    save (archive, value.existing());

    return save (archive, value.requested());
  }

  auto Implementation<tiered_storage::service::error::unavailable::Persistence>::input
    ( IArchive& archive
    ) -> Type
  {
    using Persistence = tiered_storage::artifact::Persistence;

    return Type
      { load<tiered_storage::artifact::Path> (archive)
      , load<Persistence> (archive)
      , load<Persistence> (archive)
      };
  }
}
