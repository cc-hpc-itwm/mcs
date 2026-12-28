// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/control/protocol/Version.hpp>

namespace mcs::serialization
{
  auto Implementation<mcs::tiered_storage::control::protocol::Version>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value._value);

    return archive;
  }

  auto Implementation<mcs::tiered_storage::control::protocol::Version>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<std::uint64_t> (archive)};
  }
}
