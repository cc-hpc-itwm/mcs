// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Transition.hpp>
#include <service/error/FMT/Path.hpp>
#include <service/error/FMT/State.hpp>
#include <utility>

namespace mcs::tiered_storage::service::error::unavailable
{
  Transition::Transition
    ( artifact::Path path
    , result::Status existing
    , artifact::State requested
    )
      : error::Artifact<Unavailable>
        { path
        , fmt::format
          ( "artifact '{}' cannot transition: existing={}, requested={}"
          , error::FMT::Path {path}
          , error::FMT::State {existing.state()}
          , error::FMT::State {requested}
          )
        }
      , _existing {std::move (existing)}
      , _requested {std::move (requested)}
  {}

  auto Transition::existing() const noexcept -> result::Status const&
  {
    return _existing;
  }

  auto Transition::requested() const noexcept -> artifact::State const&
  {
    return _requested;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::unavailable::Transition>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());
    save (archive, value.existing());

    return save (archive, value.requested());
  }

  auto Implementation<tiered_storage::service::error::unavailable::Transition>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type
      { load<tiered_storage::artifact::Path> (archive)
      , load<tiered_storage::service::result::Status> (archive)
      , load<tiered_storage::artifact::State> (archive)
      };
  }
}
