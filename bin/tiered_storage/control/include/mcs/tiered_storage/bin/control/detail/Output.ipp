// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/format.h>
#include <mcs/util/overloaded.hpp>
#include <mcs/util/read/prefix.hpp>

namespace mcs::tiered_storage::bin::control
{
  constexpr Output::Output (Value value) noexcept
    : _value {std::move (value)}
  {}

  constexpr Output::Output (output::Human value) noexcept
    : Output {Value {value}}
  {}

  constexpr Output::Output (output::Json value) noexcept
    : Output {Value {value}}
  {}

  template<typename Visitor>
    requires ( util::is_visitor
               < Visitor
               , output::Human const&
               , output::Json const&
               >
             )
    constexpr auto Output::visit (Visitor&& visitor) const
  {
    return std::visit (std::forward<Visitor> (visitor), _value);
  }
}

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter<mcs::tiered_storage::bin::control::Output>::parse
        ( ParseContext& context
        )
  {
    return context.begin();
  }

  template<typename FormatContext>
    constexpr auto formatter
      < mcs::tiered_storage::bin::control::Output
      >::format
        ( mcs::tiered_storage::bin::control::Output const& output
        , FormatContext& context
        ) const -> decltype (context.out())
  {
    return output.visit
      ( mcs::util::overloaded
        { [&] (mcs::tiered_storage::bin::control::output::Human const&)
            {
              return fmt::format_to (context.out(), "human");
            }
        , [&] (mcs::tiered_storage::bin::control::output::Json const&)
            {
              return fmt::format_to (context.out(), "json");
            }
        }
      );
  }
}

namespace mcs::util::read
{
  template<typename Char>
    auto Read<tiered_storage::bin::control::Output>::read
      ( State<Char>& state
      ) -> tiered_storage::bin::control::Output
  {
    if (maybe_prefix (state, "human"))
    {
      return tiered_storage::bin::control::output::Human{};
    }

    if (maybe_prefix (state, "json"))
    {
      return tiered_storage::bin::control::output::Json{};
    }

    throw state.error ("expected 'human' or 'json'");
  }
}
