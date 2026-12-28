// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <iosfwd>
#include <mcs/block_device/block/Count.hpp>

namespace mcs::block_device::block
{
  auto PrintTo (Count const&, std::ostream*) -> void;
}
