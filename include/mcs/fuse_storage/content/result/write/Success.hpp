// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <optional>

namespace mcs::fuse_storage::content::result::write
{
  struct Success
  {
    std::optional<size_t> new_size{};
  };
}
