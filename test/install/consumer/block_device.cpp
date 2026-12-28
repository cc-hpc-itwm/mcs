// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <cstdlib>
#include <mcs/block_device/block/Size.hpp>
#include <mcs/core/memory/Size.hpp>

auto main() -> int
{
  auto const size {mcs::block_device::block::Size {4096U}};

  if (  mcs::core::memory::make_size (size)
     != mcs::core::memory::make_size (4096U)
     )
  {
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
