// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <fmt/base.h>
#include <functional>

namespace mcs::testing::tiered_storage::workflow::graph
{
  struct Identifier
  {
    [[nodiscard]] constexpr explicit Identifier (std::size_t) noexcept;

    template<typename Range>
      [[nodiscard]] constexpr auto at (Range&&) const -> decltype(auto);

    [[nodiscard]] constexpr auto operator==
      ( Identifier const&
      ) const noexcept -> bool = default
      ;

  private:
    std::size_t _value;

    friend struct fmt::formatter<Identifier>;
    friend struct std::hash<Identifier>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::testing::tiered_storage::workflow::graph::Identifier>
  {
    template<typename ParseContext>
      [[nodiscard]] constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      [[nodiscard]] constexpr auto format
        ( mcs::testing::tiered_storage::workflow::graph::Identifier const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

namespace std
{
  template<>
    struct hash<mcs::testing::tiered_storage::workflow::graph::Identifier>
  {
    [[nodiscard]] auto operator()
      ( mcs::testing::tiered_storage::workflow::graph::Identifier const&
      ) const noexcept -> size_t;
  };
}

#include "detail/Identifier.ipp"
