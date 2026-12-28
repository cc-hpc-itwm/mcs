// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/IArchive.hpp>
#include <mcs/serialization/STD/unordered_set.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/Paths.hpp>
#include <service/detail/BatchAccess.hpp>
#include <utility>

namespace mcs::tiered_storage::service
{
  Paths::Paths (Storage storage)
    : Base {std::move (storage)}
  {}

  Paths::Paths (std::initializer_list<artifact::Path> values)
    : Base {values}
  {}
}

namespace mcs::tiered_storage::service::detail
{
  auto BatchAccess::paths (Paths const& paths) noexcept -> PathStorage const&
  {
    return paths.storage();
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::Paths>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.storage());
  }

  auto Implementation<tiered_storage::service::Paths>::input
    ( IArchive& archive
    ) -> Type
  {
    auto storage
      { load<mcs::tiered_storage::service::Paths::Storage> (archive)
      };

    return Type {std::move (storage)};
  }
}
