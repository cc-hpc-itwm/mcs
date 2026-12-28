// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/format.h>
#include <utility>

namespace mcs::testing::tiered_storage::workflow::graph
{
  constexpr Identifier::Identifier (std::size_t value) noexcept
    : _value {value}
  {}

  template<typename Range>
    constexpr auto Identifier::at (Range&& range) const -> decltype(auto)
  {
    return std::forward<Range> (range).at (_value);
  }
}

namespace fmt
{
  template<typename ParseContext>
    constexpr auto
      formatter< mcs::testing::tiered_storage::workflow::graph::Identifier
               >::parse
        ( ParseContext& context
        )
  {
    return context.begin();
  }

  template<typename FormatContext>
    constexpr auto
      formatter< mcs::testing::tiered_storage::workflow::graph::Identifier
               >::format
        ( mcs::testing::tiered_storage::workflow::graph::Identifier const&
            identifier
        , FormatContext& context
        ) const -> decltype (context.out())
  {
    return fmt::format_to (context.out(), "{}", identifier._value);
  }
}
