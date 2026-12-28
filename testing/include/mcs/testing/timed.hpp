// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>

namespace mcs::testing
{
  // Invoke a function and measure execution time.
  //
  // Returns: The result of the function and timer::Ticks.
  //          If the return type is void, then only the timer::Ticks.
  //
  // EXAMPLE:
  //
  //     auto const time {timed ([&] { return; })};
  //     fmt::print ("time {}\n", time);
  //
  // EXAMPLE:
  //
  //     auto const [result, time] {timed ([&] { return 42; })};
  //     fmt::print ("result {}, time {}\n", result, time);
  //
  template< long ClockScale = 1'000L
          , typename Clock = std::chrono::steady_clock
          , typename Fun
          >
    [[nodiscard]] auto timed (Fun&&);
}

#include "detail/timed.ipp"
