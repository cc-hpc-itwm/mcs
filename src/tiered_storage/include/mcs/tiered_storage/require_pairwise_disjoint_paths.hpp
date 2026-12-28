// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/configuration/Backing.hpp>
#include <mcs/tiered_storage/configuration/Mountpoint.hpp>
#include <mcs/tiered_storage/control/Path.hpp>

namespace mcs::tiered_storage
{
  auto require_pairwise_disjoint_paths
    ( configuration::Mountpoint const&
    , configuration::Backing const&
    ) -> void
    ;

  auto require_pairwise_disjoint_paths
    ( configuration::Mountpoint const&
    , configuration::Backing const&
    , control::Path const&
    ) -> void
    ;
}
