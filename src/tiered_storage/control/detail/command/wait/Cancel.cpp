// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/control/detail/command/wait/Cancel.hpp>

namespace mcs::serialization
{
  auto Implementation<tiered_storage::control::detail::command::wait::Cancel>
    ::output (OArchive& archive, Type const& value) -> OArchive&
  {
    return save (archive, value.id);
  }

  auto Implementation<tiered_storage::control::detail::command::wait::Cancel>
    ::input (IArchive& archive) -> Type
  {
    return Type {.id = load<tiered_storage::service::wait::ID> (archive)};
  }
}
