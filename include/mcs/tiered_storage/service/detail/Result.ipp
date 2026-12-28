// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/format.h>
#include <mcs/util/overloaded.hpp>

namespace mcs::tiered_storage::service
{
  template<typename Visitor>
    requires ( util::is_visitor
               < Visitor
               , result::Status const&
               , result::Unknown const&
               , result::Invalid const&
               , result::Conflict const&
               , result::Unavailable const&
               , result::TimedOut const&
               , result::Failed const&
               >
             )
    auto Result::visit (Visitor&& visitor) const
  {
    return std::visit (std::forward<Visitor> (visitor), _value);
  }
}

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter<mcs::tiered_storage::service::Result>::parse
      ( ParseContext& context
      )
  {
    return context.begin();
  }

  template<typename FormatContext>
    auto formatter<mcs::tiered_storage::service::Result>::format
      ( mcs::tiered_storage::service::Result const& value
      , FormatContext& context
      ) const -> decltype (context.out())
  {
    namespace result = mcs::tiered_storage::service::result;

    return value.visit
      ( mcs::util::overloaded
        { [&] (result::Status const& status)
          {
            return fmt::format_to
              ( context.out()
              , "status persistence={}, state={}"
              , status.persistence()
              , status.state()
              );
          }
        , [&] (result::Unknown const&)
          {
            return fmt::format_to
              ( context.out()
              , "unknown"
              );
          }
        , [&] (result::Invalid const& result)
          {
            return fmt::format_to
              ( context.out()
              , "invalid: {}"
              , result.reason()
              );
          }
        , [&] (result::Conflict const& result)
          {
            return fmt::format_to
              ( context.out()
              , "conflict: {}"
              , result.reason()
              );
          }
        , [&] (result::Unavailable const& result)
          {
            return fmt::format_to
              ( context.out()
              , "unavailable: {}"
              , result.reason()
              );
          }
        , [&] (result::TimedOut const&)
          {
            return fmt::format_to
              ( context.out()
              , "timed_out"
              );
          }
        , [&] (result::Failed const& result)
          {
            return fmt::format_to
              ( context.out()
              , "failed: {}"
              , result.reason()
              );
          }
        }
      );
  }
}
