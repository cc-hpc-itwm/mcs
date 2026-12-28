// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <concepts>
#include <filesystem>
#include <span>

namespace mcs::util
{
  // True if no resolved path equals or contains another. Resolve
  // symlinks in component order and allow nonexistent
  // components. Relative paths use the current directory. Empty
  // paths, embedded nulls, dangling symlinks and filesystem errors
  // throw filesystem_error. Component-resolution errors retain the
  // input as path1 and the failing component as path2. Does not
  // detect bind-mount aliases or guard against concurrent changes.
  //
  // EXAMPLE:
  //
  //     auto const local {std::filesystem::path {"/data/local"}};
  //     auto const backing {std::filesystem::path {"/data/backing"}};
  //     ASSERT_TRUE (are_pairwise_disjoint (local, backing));
  //     ASSERT_FALSE (are_pairwise_disjoint (local, local / "child"));
  //
  template<std::same_as<std::filesystem::path>... Paths>
    [[nodiscard]] auto are_pairwise_disjoint (Paths const&...) -> bool;

  [[nodiscard]] auto are_pairwise_disjoint
    ( std::span<std::filesystem::path const>
    ) -> bool
    ;
}

#include "detail/are_pairwise_disjoint.ipp"
