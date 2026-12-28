// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <iosfwd>
#include <mcs/core/memory/Range.hpp>
#include <mcs/testing/core/printer/memory/Offset.hpp>

namespace mcs::core::memory
{
  auto PrintTo (Range const&, std::ostream*) -> void;
}
