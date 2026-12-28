// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/fuse/low_level.hpp>
#include <string>
#include <vector>

namespace mcs::fuse_storage::state
{
  // Snapshot taken by opendir and consumed by readdir and readdirplus.
  //
  struct DirectoryHandle
  {
    struct Entry
    {
      std::string name;
      ::fuse_entry_param entry_param;
    };
    std::vector<Entry> entries;
  };
}
