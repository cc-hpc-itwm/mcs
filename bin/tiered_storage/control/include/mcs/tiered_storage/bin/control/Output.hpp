// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/util/is_visitor.hpp>
#include <mcs/util/read/Read.hpp>
#include <mcs/util/read/State.hpp>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::bin::control
{
  namespace output
  {
    struct Human{};
    struct Json{};
  }

  struct Output
  {
    constexpr Output (output::Human) noexcept;
    constexpr Output (output::Json) noexcept;

    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor
                 , output::Human const&
                 , output::Json const&
                 >
               )
      constexpr auto visit (Visitor&&) const;

  private:
    using Value = std::variant<output::Human, output::Json>;

    Value _value;

    constexpr Output (Value) noexcept;

    friend struct fmt::formatter<Output>;
    friend struct util::read::Read<Output>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::bin::control::Output>
  {
    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      constexpr auto format
        ( mcs::tiered_storage::bin::control::Output const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

namespace mcs::util::read
{
  template<>
    struct Read<tiered_storage::bin::control::Output>
  {
    template<typename Char>
      static auto read (State<Char>&)
        -> tiered_storage::bin::control::Output;
  };
}

#include "detail/Output.ipp"
