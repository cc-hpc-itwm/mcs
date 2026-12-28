// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

namespace mcs::fuse_storage::state::inode::kind
{
  struct Symlink
  {
    char const* target_name;
  };
}
