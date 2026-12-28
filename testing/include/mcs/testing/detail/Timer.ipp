// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <ratio>

namespace mcs::testing
{
  template<long ClockScale, typename Clock>
    auto Timer<ClockScale, Clock>::stop()&& -> timer::Ticks<ClockScale>
  {
    using Duration = std::chrono::duration<long, std::ratio<1L, ClockScale>>;

    return std::chrono::duration_cast<Duration>
      ( Clock::now() - _start
      ).count()
      ;
  }
}
