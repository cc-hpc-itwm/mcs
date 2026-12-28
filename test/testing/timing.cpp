// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <chrono>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <mcs/testing/Timer.hpp>
#include <mcs/testing/timed.hpp>
#include <utility>

namespace
{
  struct Clock
  {
    static inline auto _elapsed {std::chrono::milliseconds {0}};

    [[nodiscard]] static auto now() noexcept
      -> std::chrono::steady_clock::time_point
    {
      return std::chrono::steady_clock::time_point {_elapsed};
    }
  };

  TEST (TestingTiming, timer_measures_elapsed_ticks)
  {
    Clock::_elapsed = std::chrono::milliseconds {100};
    auto timer {mcs::testing::Timer<1'000L, Clock>{}};
    Clock::_elapsed = std::chrono::milliseconds {600};

    auto const ticks {std::move (timer).stop()};
    EXPECT_EQ (ticks.value(), 500);
    EXPECT_EQ (ticks.per_second (10), 20);
    EXPECT_EQ (fmt::format ("{}", ticks), "500 sec/1000");
  }

  TEST (TestingTiming, timed_measures_void_and_value_calls)
  {
    Clock::_elapsed = std::chrono::milliseconds {0};
    auto const ticks
      { mcs::testing::timed<1'000L, Clock>
        ( []() noexcept
          {
            Clock::_elapsed += std::chrono::milliseconds {250};
          }
        )
      };
    auto const [result, result_ticks]
      { mcs::testing::timed<1'000L, Clock>
        ( []() noexcept
          {
            Clock::_elapsed += std::chrono::milliseconds {750};
            return 42;
          }
        )
      };

    EXPECT_EQ (ticks.value(), 250);
    EXPECT_EQ (result, 42);
    EXPECT_EQ (result_ticks.value(), 750);
  }
}
