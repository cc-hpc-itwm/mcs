// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/testing/core/random/memory/Offset.hpp>

namespace mcs::testing::random
{
  auto value<core::memory::Offset>::operator()() -> core::memory::Offset
  {
    return core::memory::make_offset (Base::operator()());
  }
}
