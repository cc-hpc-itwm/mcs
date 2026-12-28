// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/format.h>
#include <mcs/util/overloaded.hpp>

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter
      < mcs::tiered_storage::bin::control::FMT::Success
      >::parse
        ( ParseContext& context
        )
  {
    return context.begin();
  }

  template<typename FormatContext>
    auto formatter
      < mcs::tiered_storage::bin::control::FMT::Success
      >::format
        ( Type const& value
        , FormatContext& context
        ) const -> decltype (context.out())
  {
    namespace cli = mcs::tiered_storage::bin::control;

    return value._output.visit
      ( mcs::util::overloaded
        { [&] (cli::output::Json const&)
          {
            return fmt::format_to (context.out(), "{{\"ok\":true}}");
          }
        , [&] (cli::output::Human const&)
          {
            return fmt::format_to (context.out(), "ok");
          }
        }
      );
  }
}
