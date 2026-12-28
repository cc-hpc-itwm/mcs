// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/testing/block_device/printer/block/Count.hpp>
#include <ostream>
#include <string>

namespace mcs::block_device::block
{
  auto PrintTo (Count const& value, std::ostream* stream) -> void
  {
    *stream << fmt::format ("{}", value);
  }
}
