// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <array>

namespace mcs::util
{
  template<std::same_as<std::filesystem::path>... Paths>
    auto are_pairwise_disjoint (Paths const&... paths) -> bool
  {
    return are_pairwise_disjoint
      ( std::array<std::filesystem::path, sizeof... (Paths)> {paths...}
      );
  }
}
