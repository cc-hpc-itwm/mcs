// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <cstdint>
#include <mcs/testing/tiered_storage/workflow/artifact/Description.hpp>
#include <mcs/testing/tiered_storage/workflow/graph/Graph.hpp>
#include <vector>

namespace mcs::testing::tiered_storage::workflow::placement
{
  struct Plan
  {
    std::vector<std::size_t> stage_nodes;

    [[nodiscard]] auto operator== (Plan const&) const -> bool = default;
  };

  [[nodiscard]] auto generate
    ( graph::Graph const&
    , std::vector<artifact::Description> const&
    , std::size_t nodes
    , double same_node_probability
    , std::uint64_t seed
    ) -> Plan
    ;

  auto validate
    ( graph::Graph const&
    , std::vector<artifact::Description> const&
    , Plan const&
    , std::size_t nodes
    ) -> void
    ;
}
