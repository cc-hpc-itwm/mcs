// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>
#include <mcs/testing/timer/Ticks.hpp>

namespace mcs::testing
{
  template< long ClockScale = 1'000L
          , typename Clock = std::chrono::steady_clock
          >
    struct Timer
  {
    [[nodiscard]] auto stop()&& -> timer::Ticks<ClockScale>;

  private:
    decltype (Clock::now()) _start {Clock::now()};
  };
}

#include "detail/Timer.ipp"
