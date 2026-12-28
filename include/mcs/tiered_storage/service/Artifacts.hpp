// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <initializer_list>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/service/Batch.hpp>
#include <mcs/tiered_storage/service/detail/BatchAccess.fwd.hpp>
#include <unordered_map>
#include <utility>

namespace mcs::tiered_storage::service
{
  struct Artifacts
    : private Batch
        < std::unordered_map<artifact::Path, artifact::Persistence>
        >
  {
    [[nodiscard]] Artifacts
      ( std::unordered_map<artifact::Path, artifact::Persistence>
      );
    [[nodiscard]] Artifacts
      ( std::initializer_list
          < std::pair<artifact::Path const, artifact::Persistence>
          >
      );

  private:
    using Storage = std::unordered_map
                  < artifact::Path
                  , artifact::Persistence
                  >
      ;
    using Base = Batch<Storage>;

    friend struct detail::BatchAccess;
    friend struct serialization::Implementation<Artifacts>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::Artifacts>
  {
    using Type = tiered_storage::service::Artifacts;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
