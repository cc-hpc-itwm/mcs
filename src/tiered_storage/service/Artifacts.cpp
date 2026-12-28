// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/IArchive.hpp>
#include <mcs/serialization/STD/unordered_map.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/Artifacts.hpp>
#include <service/detail/BatchAccess.hpp>
#include <utility>

namespace mcs::tiered_storage::service
{
  Artifacts::Artifacts (Storage storage)
    : Base {std::move (storage)}
  {}

  Artifacts::Artifacts (std::initializer_list<Storage::value_type> values)
    : Base {values}
  {}
}

namespace mcs::tiered_storage::service::detail
{
  auto BatchAccess::artifacts
    ( Artifacts const& artifacts
    ) noexcept -> ArtifactStorage const&
  {
    return artifacts.storage();
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::Artifacts>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.storage());
  }

  auto Implementation<tiered_storage::service::Artifacts>::input
    ( IArchive& archive
    ) -> Type
  {
    auto storage
      { load<mcs::tiered_storage::service::Artifacts::Storage> (archive)
      };

    return Type {std::move (storage)};
  }
}
