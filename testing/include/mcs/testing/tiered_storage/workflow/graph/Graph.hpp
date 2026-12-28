// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/testing/tiered_storage/workflow/graph/Identifier.hpp>
#include <vector>

namespace mcs::testing::tiered_storage::workflow::graph
{
  struct Stage
  {
    Identifier identifier;
    std::vector<Identifier> inputs;
    std::vector<Identifier> outputs;

    [[nodiscard]] auto operator== (Stage const&) const -> bool = default;
  };

  struct Artifact
  {
    Identifier identifier;
    std::vector<Identifier> producers;
    std::vector<Identifier> consumers;

    [[nodiscard]] auto operator== (Artifact const&) const -> bool = default;
  };

  struct Graph
  {
    std::vector<Stage> stages;
    std::vector<Artifact> artifacts;

    [[nodiscard]] auto operator== (Graph const&) const -> bool = default;
  };
}
