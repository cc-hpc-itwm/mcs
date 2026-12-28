// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>

namespace mcs::serialization
{
  auto Implementation<tiered_storage::artifact::Persistence>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value._value);

    return archive;
  }

  auto Implementation<tiered_storage::artifact::Persistence>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Value> (archive)};
  }
}
