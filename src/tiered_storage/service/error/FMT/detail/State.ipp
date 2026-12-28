// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/util/overloaded.hpp>

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter
      < mcs::tiered_storage::service::error::FMT::State
      >::parse
        ( ParseContext& context
        )
    {
      return context.begin();
    }

  template<typename FormatContext>
    auto formatter
      < mcs::tiered_storage::service::error::FMT::State
      >::format
        ( Type const& value
        , FormatContext& context
        ) const -> decltype (context.out())
  {
    using ExportFailed = mcs::tiered_storage::artifact::state::ExportFailed;

    return value._state.visit
      ( mcs::util::overloaded
        { [&] (ExportFailed const& failed)
          {
            return fmt::format_to
              ( context.out()
              , "{} (error='{}')"
              , value._state
              , failed.error
              );
          }
        , [&] (auto const&)
          {
            return fmt::format_to (context.out(), "{}", value._state);
          }
        }
      );
  }
}
