// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/STD/optional.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Artifact.hpp>
#include <optional>
#include <service/error/FMT/Path.hpp>
#include <service/error/FMT/State.hpp>
#include <utility>

namespace mcs::tiered_storage::service::error::unavailable
{
  Artifact::Artifact
    ( artifact::Path path
    , std::optional<result::Status> existing
    )
      : error::Artifact<Unavailable>
        { path
        , existing
          ? fmt::format
            ( "artifact '{}' is not available: state={}"
            , error::FMT::Path {path}
            , error::FMT::State {existing->state()}
            )
          : fmt::format
            ( "temporary artifact '{}' is not local"
            , error::FMT::Path {path}
            )
        }
      , _existing {std::move (existing)}
  {}

  auto Artifact::existing
    (
    ) const noexcept -> std::optional<result::Status> const&
  {
    return _existing;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::unavailable::Artifact>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());

    return save (archive, value.existing());
  }

  auto Implementation<tiered_storage::service::error::unavailable::Artifact>::input
    ( IArchive& archive
    ) -> Type
  {
    using Status = tiered_storage::service::result::Status;

    return Type
      { load<tiered_storage::artifact::Path> (archive)
      , load<std::optional<Status>> (archive)
      };
  }
}
