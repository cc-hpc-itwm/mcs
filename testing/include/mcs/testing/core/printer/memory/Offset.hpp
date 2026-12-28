// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <iosfwd>
#include <mcs/core/memory/Offset.hpp>

namespace mcs::core::memory
{
  auto PrintTo (Offset const&, std::ostream*) -> void;
}
