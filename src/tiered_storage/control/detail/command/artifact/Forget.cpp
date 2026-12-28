// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/unordered_set.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Forget.hpp>

namespace mcs::serialization
{
  auto Implementation
    < tiered_storage::control::detail::command::artifact::Forget
    >::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.paths);
  }

  auto Implementation
    < tiered_storage::control::detail::command::artifact::Forget
    >::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {.paths = load<tiered_storage::service::Paths> (archive)};
  }
}
