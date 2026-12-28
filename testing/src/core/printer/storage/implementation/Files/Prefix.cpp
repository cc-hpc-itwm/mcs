// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/testing/core/printer/storage/implementation/Files/Prefix.hpp>
#include <ostream>
#include <string>

namespace mcs::core::storage::implementation
{
  auto PrintTo (Files::Prefix const& value, std::ostream* stream) -> void
  {
    *stream << fmt::format ("{}", value);
  }
}
