// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/error/Overlapping.hpp>
#include <mcs/tiered_storage/require_pairwise_disjoint_paths.hpp>
#include <mcs/util/are_pairwise_disjoint.hpp>

namespace mcs::tiered_storage
{
  auto require_pairwise_disjoint_paths
    ( configuration::Mountpoint const& mountpoint
    , configuration::Backing const& backing
    ) -> void
  {
    if (!util::are_pairwise_disjoint (mountpoint.path(), backing.path()))
    {
      throw error::Overlapping {mountpoint, backing};
    }
  }

  auto require_pairwise_disjoint_paths
    ( configuration::Mountpoint const& mountpoint
    , configuration::Backing const& backing
    , control::Path const& control_path
    ) -> void
  {
    if ( ! util::are_pairwise_disjoint
           ( mountpoint.path()
           , backing.path()
           , control_path.path()
           )
       )
    {
      throw error::Overlapping {mountpoint, backing, control_path};
    }
  }
}
