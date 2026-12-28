// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <concepts>
#include <fmt/base.h>

namespace mcs::testing
{
  template<long, typename> struct Timer;
}

namespace mcs::testing::timer
{
  template<long ClockScale>
    struct Ticks
  {
    [[nodiscard]] constexpr auto clock_scale() const noexcept -> long;
    [[nodiscard]] operator long() const noexcept;
    [[nodiscard]] auto value() const noexcept;

    template<std::integral I>
      [[nodiscard]] constexpr auto per_second (I) const -> long;

  private:
    template<long, typename> friend struct mcs::testing::Timer;

    [[nodiscard]] constexpr Ticks (long) noexcept;

    long _value;
  };
}

namespace fmt
{
  template<long ClockScale>
    struct formatter<mcs::testing::timer::Ticks<ClockScale>>
  {
    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      constexpr auto format
        ( mcs::testing::timer::Ticks<ClockScale> const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

#include "detail/Ticks.ipp"
