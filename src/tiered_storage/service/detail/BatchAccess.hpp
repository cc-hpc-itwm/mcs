// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/service/Artifacts.hpp>
#include <mcs/tiered_storage/service/Paths.hpp>
#include <unordered_map>
#include <unordered_set>

namespace mcs::tiered_storage::service::detail
{
  struct BatchAccess
  {
    using ArtifactStorage = std::unordered_map
                          < artifact::Path
                          , artifact::Persistence
                          >;
    using PathStorage = std::unordered_set<artifact::Path>;

    [[nodiscard]] static auto artifacts
      ( Artifacts const&
      ) noexcept -> ArtifactStorage const&
      ;
    [[nodiscard]] static auto paths
      ( Paths const&
      ) noexcept -> PathStorage const&
      ;
  };
}
