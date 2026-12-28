// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <cstddef>
#include <mcs/util/RangesIterator.hpp>
#include <mcs/util/copy_at_most_n.hpp>
#include <mcs/util/select.hpp>
#include <span>
#include <vector>

namespace mcs::testing::libraries
{
  [[nodiscard]] auto copy_selection
    ( std::span<int const> source
    , std::span<int> destination
    , std::size_t offset
    , std::size_t count
    ) -> std::span<int>;

  [[nodiscard]] auto first_element (std::vector<std::vector<int>> const&)
    -> int;

  auto copy_selection
    ( std::span<int const> source
    , std::span<int> destination
    , std::size_t offset
    , std::size_t count
    ) -> std::span<int>
  {
    auto const selected {util::select (source, offset, count)};
    auto const end
      { util::copy_at_most_n
          ( selected.begin(), selected.end()
          , destination.size()
          , destination.begin()
          )
      };
    return std::span<int> {destination.begin(), end};
  }

  auto first_element (std::vector<std::vector<int>> const& ranges) -> int
  {
    auto const position {util::RangesIterator {ranges}};
    return **position;
  }
}
