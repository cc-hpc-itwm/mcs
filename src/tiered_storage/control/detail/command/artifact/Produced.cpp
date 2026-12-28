// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/unordered_map.hpp>
#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Produced.hpp>
#include <utility>

namespace mcs::serialization
{
  auto Implementation
    < tiered_storage::control::detail::command::artifact::Produced
    >::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.artifacts);
    save (archive, value.retry);

    return archive;
  }

  auto Implementation
    < tiered_storage::control::detail::command::artifact::Produced
    >::input
    ( IArchive& archive
    ) -> Type
  {
    auto artifacts {load<decltype (Type::artifacts)> (archive)};

    return tiered_storage::control::detail::command::artifact::Produced
      { .artifacts = std::move (artifacts)
      , .retry = load<bool> (archive)
      };
  }
}
