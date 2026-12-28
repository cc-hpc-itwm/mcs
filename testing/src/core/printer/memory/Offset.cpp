// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/testing/core/printer/memory/Offset.hpp>
#include <ostream>
#include <string>

namespace mcs::core::memory
{
  auto PrintTo (Offset const& value, std::ostream* stream) -> void
  {
    *stream << fmt::format ("{}", value);
  }
}
