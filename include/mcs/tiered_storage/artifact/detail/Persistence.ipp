// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/format.h>
#include <mcs/util/overloaded.hpp>
#include <mcs/util/read/prefix.hpp>

namespace mcs::tiered_storage::artifact
{
  constexpr Persistence::Persistence (Value value) noexcept
    : _value {std::move (value)}
  {}

  constexpr Persistence::Persistence (persistence::Temporary value) noexcept
    : Persistence {Value {value}}
  {}
  constexpr Persistence::Persistence (persistence::Persistent value) noexcept
    : Persistence {Value {value}}
  {}

  template<typename Visitor>
    requires ( util::is_visitor
               < Visitor
               , persistence::Temporary const&
               , persistence::Persistent const&
               >
             )
    constexpr auto Persistence::visit (Visitor&& visitor) const
  {
    return std::visit (std::forward<Visitor> (visitor), _value);
  }
}

namespace fmt
{
  template<typename ParseContext>
    constexpr auto
      formatter<mcs::tiered_storage::artifact::Persistence>::parse
        ( ParseContext& context
        )
  {
    return context.begin();
  }

  template<typename FormatContext>
    constexpr auto
      formatter<mcs::tiered_storage::artifact::Persistence>::format
        ( mcs::tiered_storage::artifact::Persistence const& value
        , FormatContext& context
        ) const -> decltype (context.out())
  {
    return value.visit
      ( mcs::util::overloaded
        { [&] (mcs::tiered_storage::artifact::persistence::Temporary const&)
          {
            return fmt::format_to (context.out(), "temporary");
          }
        , [&] (mcs::tiered_storage::artifact::persistence::Persistent const&)
          {
            return fmt::format_to (context.out(), "persistent");
          }
        }
      );
  }
}

namespace mcs::util::read
{
  template<typename Char>
    auto Read<tiered_storage::artifact::Persistence>::read
      ( State<Char>& state
      ) -> tiered_storage::artifact::Persistence
  {
    if (maybe_prefix (state, "temporary"))
    {
      return tiered_storage::artifact::persistence::Temporary{};
    }

    if (maybe_prefix (state, "persistent"))
    {
      return tiered_storage::artifact::persistence::Persistent{};
    }

    throw state.error ("expected 'temporary' or 'persistent'");
  }
}
