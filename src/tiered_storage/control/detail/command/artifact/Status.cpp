// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Status.hpp>
#include <utility>

namespace mcs::serialization
{
  auto Implementation
    < tiered_storage::control::detail::command::artifact::Status
    >::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.paths);
  }

  auto Implementation
    < tiered_storage::control::detail::command::artifact::Status
    >::input
    ( IArchive& archive
    ) -> Type
  {
    auto paths {load<tiered_storage::service::Paths> (archive)};

    return tiered_storage::control::detail::command::artifact::Status
      { std::move (paths)
      };
  }
}
