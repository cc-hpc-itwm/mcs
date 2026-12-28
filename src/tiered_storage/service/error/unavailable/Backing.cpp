// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Backing.hpp>
#include <service/error/FMT/Path.hpp>
#include <service/error/FMT/State.hpp>
#include <utility>

namespace mcs::tiered_storage::service::error::unavailable
{
  Backing::Backing (artifact::Path path, result::Status existing)
    : error::Artifact<Unavailable>
      { path
      , fmt::format
        ( "artifact '{}' has no complete backing copy: state={}"
        , error::FMT::Path {path}
        , error::FMT::State {existing.state()}
        )
      }
    , _existing {std::move (existing)}
  {}

  auto Backing::existing() const noexcept -> result::Status const&
  {
    return _existing;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::unavailable::Backing>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());

    return save (archive, value.existing());
  }

  auto Implementation<tiered_storage::service::error::unavailable::Backing>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type
      { load<tiered_storage::artifact::Path> (archive)
      , load<tiered_storage::service::result::Status> (archive)
      };
  }
}
