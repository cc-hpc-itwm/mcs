// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/fuse_storage/Content.hpp>
#include <mcs/fuse_storage/state/inode/Kind.hpp>

namespace mcs::fuse_storage::state
{
  template<is_content Content, typename Kind>
    requires (inode::is_kind<Content, Kind>)
    struct Inode;
}
