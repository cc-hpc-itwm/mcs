// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <gtest/gtest.h>
#include <list>
#include <mcs/util/RangesIterator.hpp>
#include <stdexcept>
#include <vector>

namespace
{
  struct Range
  {
    [[nodiscard]] constexpr explicit Range (int begin, int end)
      : _begin {begin}
      , _end {end}
    {
      if (_end < _begin)
      {
        throw std::invalid_argument
          { fmt::format
             ( "Range::Range ({}, {}): begin must not exceed end"
             , _begin
             , _end
             )
          };
      }
    }

    int _begin;
    int _end;
  };

  [[nodiscard]] constexpr auto begin (Range const& range) noexcept -> int
  {
    return range._begin;
  }
  [[nodiscard]] constexpr auto end (Range const& range) noexcept -> int
  {
    return range._end;
  }

  using Ranges = std::list<Range>;
}

namespace mcs::util
{
  TEST (UtilRangesIterator, default_constructed_is_at_end)
  {
    ASSERT_FALSE (RangesIterator<Ranges>{});
  }

  TEST (UtilRangesIterator, default_constructed_equals_default_constructed)
  {
    ASSERT_TRUE (RangesIterator<Ranges>{} == RangesIterator<Ranges>{});
    ASSERT_FALSE (RangesIterator<Ranges>{} != RangesIterator<Ranges>{});
  }

  TEST (UtilRangesIterator, skips_empty_ranges)
  {
    auto const ranges
      { Ranges
        { Range {1, 1}
        , Range {2, 4}
        , Range {5, 5}
        , Range {7, 9}
        , Range {10, 10}
        }
      };
    auto const expected {std::vector<int> {2, 3, 7, 8}};
    auto actual {std::vector<int>{}};

    for (auto value {RangesIterator {ranges}}; value; ++value)
    {
      actual.emplace_back (*value);
    }

    EXPECT_EQ (actual, expected);
  }

  TEST (UtilRangesIterator, all_empty_ranges_are_at_end)
  {
    auto const ranges {Ranges {Range {1, 1}, Range {2, 2}}};

    ASSERT_FALSE (RangesIterator {ranges});
  }

  TEST (UtilRangesIterator, equality_distinguishes_positions_in_one_range)
  {
    auto const ranges {Ranges {Range {1, 4}}};
    auto first {RangesIterator {ranges}};
    auto same_position {first};
    auto second {first};
    ++second;

    EXPECT_EQ (first, same_position);
    EXPECT_NE (first, second);
  }
}
