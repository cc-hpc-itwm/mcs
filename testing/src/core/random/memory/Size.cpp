// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/testing/core/random/memory/Size.hpp>

namespace mcs::testing::random
{
  auto value<core::memory::Size>::operator()() -> core::memory::Size
  {
    return core::memory::make_size (Base::operator()());
  }
}
