// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <mcs/testing/tiered_storage/workflow/graph/Graph.hpp>
#include <vector>

namespace mcs::testing::tiered_storage::workflow::graph
{
  namespace chain
  {
    struct Description
    {
      std::size_t length{};
    };

    [[nodiscard]] auto generate (Description) -> Graph;
  }

  namespace fork_and_join
  {
    struct Description
    {
      std::size_t prefix_length{};
      std::vector<std::size_t> branch_lengths;
      std::size_t suffix_length{};
    };

    [[nodiscard]] auto generate (Description const&) -> Graph;
  }
}
