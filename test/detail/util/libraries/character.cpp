// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/util/isdigit.hpp>
#include <mcs/util/isspace.hpp>

namespace mcs::testing::libraries
{
  [[nodiscard]] auto classify_character (char) noexcept -> bool;

  auto classify_character (char character) noexcept -> bool
  {
    return util::isdigit (character) || util::isspace (character);
  }
}
