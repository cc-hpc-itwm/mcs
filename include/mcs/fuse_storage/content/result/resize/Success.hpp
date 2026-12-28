// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>

namespace mcs::fuse_storage::content::result::resize
{
  struct Success
  {
    size_t new_size{};
  };
}
