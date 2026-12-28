// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/conflict/Artifact.hpp>
#include <service/error/FMT/Path.hpp>
#include <service/error/FMT/State.hpp>
#include <utility>

namespace mcs::tiered_storage::service::error::conflict
{
  Artifact::Artifact
    ( artifact::Path path
    , result::Status existing
    , result::Status requested
    )
      : error::Artifact<Conflict>
        { path
        , fmt::format
          ( "conflicting artifact '{}': existing persistence={}, state={}; "
            "requested persistence={}, state={}"
          , error::FMT::Path {path}
          , existing.persistence()
          , error::FMT::State {existing.state()}
          , requested.persistence()
          , error::FMT::State {requested.state()}
          )
        }
      , _existing {std::move (existing)}
      , _requested {std::move (requested)}
  {}

  auto Artifact::existing() const noexcept -> result::Status const&
  {
    return _existing;
  }

  auto Artifact::requested() const noexcept -> result::Status const&
  {
    return _requested;
  }
}

namespace mcs::serialization
{
  auto Implementation
    < tiered_storage::service::error::conflict::Artifact
    >::output
      ( OArchive& archive
      , Type const& value
      ) -> OArchive&
  {
    save (archive, value.path());
    save (archive, value.existing());

    return save (archive, value.requested());
  }

  auto Implementation
    < tiered_storage::service::error::conflict::Artifact
    >::input
      ( IArchive& archive
      ) -> Type
  {
    using Status = tiered_storage::service::result::Status;

    return Type
      { load<mcs::tiered_storage::artifact::Path> (archive)
      , load<Status> (archive)
      , load<Status> (archive)
      };
  }
}
