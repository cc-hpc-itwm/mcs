// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <chrono>
#include <mcs/util/try_make_steady_clock_deadline.hpp>
#include <optional>

namespace mcs::util::detail
{
  auto try_make_steady_clock_deadline
    ( std::chrono::milliseconds timeout
    ) noexcept -> std::optional<std::chrono::steady_clock::time_point>
  {
    using Clock = std::chrono::steady_clock;

    auto const now {Clock::now()};

    // Both the converted duration and the resulting time point must fit.
    auto const remaining
      { Clock::time_point::max() - std::max (now, Clock::time_point{})
      };

    if (  timeout < std::chrono::milliseconds::zero()
       || timeout > std::chrono::duration_cast<std::chrono::milliseconds>
            (remaining)
       )
    {
      return {};
    }

    return now + timeout;
  }
}
