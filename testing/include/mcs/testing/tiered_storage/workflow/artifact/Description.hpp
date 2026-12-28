// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <mcs/testing/tiered_storage/workflow/graph/Graph.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <vector>

namespace mcs::testing::tiered_storage::workflow::artifact
{
  struct Description
  {
    graph::Identifier identifier {0UL};
    std::size_t size{};
    mcs::tiered_storage::artifact::Persistence persistence;
  };

  [[nodiscard]] auto describe
    ( graph::Graph const&
    , std::size_t size
    , double persistent_fraction
    , std::uint64_t seed
    ) -> std::vector<Description>
    ;

  auto write
    ( std::filesystem::path const&
    , Description const&
    , std::size_t block_size
    ) -> void
    ;
  auto validate
    ( std::filesystem::path const&
    , Description const&
    , std::size_t block_size
    ) -> void
    ;
}
