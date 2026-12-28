// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/format.h>
#include <mcs/util/overloaded.hpp>

namespace mcs::tiered_storage::artifact
{
  template<typename Visitor>
    requires ( util::is_visitor
               < Visitor
               , state::LocalTemporary const&
               , state::LocalDirty const&
               , state::Copying const&
               , state::LocalAndBacking const&
               , state::Released const&
               , state::ExportFailed const&
               , state::BackingOnly const&
               >
             )
    auto State::visit (Visitor&& visitor) const
  {
    return std::visit (std::forward<Visitor> (visitor), _value);
  }
}

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter<mcs::tiered_storage::artifact::State>::parse
      ( ParseContext& context
      )
  {
    return context.begin();
  }

  template<typename FormatContext>
    auto formatter<mcs::tiered_storage::artifact::State>::format
      ( mcs::tiered_storage::artifact::State const& value
      , FormatContext& context
      ) const -> decltype (context.out())
  {
    namespace state = mcs::tiered_storage::artifact::state;

    return value.visit
      ( mcs::util::overloaded
        { [&] (state::LocalTemporary const&)
          {
            return fmt::format_to (context.out(), "local_temporary");
          }
        , [&] (state::LocalDirty const&)
          {
            return fmt::format_to (context.out(), "local_dirty");
          }
        , [&] (state::Copying const&)
          {
            return fmt::format_to (context.out(), "copying");
          }
        , [&] (state::LocalAndBacking const&)
          {
            return fmt::format_to (context.out(), "local_and_backing");
          }
        , [&] (state::Released const&)
          {
            return fmt::format_to (context.out(), "released");
          }
        , [&] (state::ExportFailed const&)
          {
            return fmt::format_to (context.out(), "export_failed");
          }
        , [&] (state::BackingOnly const&)
          {
            return fmt::format_to (context.out(), "backing_only");
          }
        }
      );
  }
}
