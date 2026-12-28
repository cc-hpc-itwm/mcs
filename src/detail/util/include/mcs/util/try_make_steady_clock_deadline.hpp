// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>
#include <optional>

namespace mcs::util::detail
{
  // Return a deadline measured from the current steady-clock time.
  // Returns Nothing for negative timeouts or when either the
  // conversion to clock ticks or the resulting deadline would exceed
  // the range. Zero returns the sampled current time.
  //
  // EXAMPLE:
  //
  //     auto const deadline
  //       { try_make_steady_clock_deadline (std::chrono::milliseconds {250})
  //       };
  //     ASSERT_TRUE (deadline.has_value());
  //     EXPECT_GT (*deadline, std::chrono::steady_clock::time_point{});
  //     EXPECT_FALSE
  //       ( try_make_steady_clock_deadline (std::chrono::milliseconds {-1})
  //       );
  //
  [[nodiscard]] auto try_make_steady_clock_deadline
    ( std::chrono::milliseconds
    ) noexcept -> std::optional<std::chrono::steady_clock::time_point>
    ;
}
