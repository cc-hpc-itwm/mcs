// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/format.h>
#include <mcs/tiered_storage/bin/control/FMT/detail/escape_json.hpp>
#include <mcs/util/overloaded.hpp>
#include <mcs/util/true_once.hpp>

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter
      < mcs::tiered_storage::bin::control::FMT::Result
      >::parse
        ( ParseContext& context
        )
  {
    return context.begin();
  }

  template<typename FormatContext>
    auto formatter
      < mcs::tiered_storage::bin::control::FMT::Result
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
            // \todo fmt::range, fmt::join
            auto out {fmt::format_to (context.out(), "[")};

            auto first {mcs::util::TrueOnce{}};

            value._results.for_each
              ( [&] (auto const& location, auto const& outcome)
                {
                  out = fmt::format_to
                    ( out
                    , R"({}{{"location":"{}","outcome":{}}})"
                    , first ? "" : ","
                    , cli::FMT::detail::escape_json (location.path().string())
                    , Type::outcome_json (outcome)
                    );
                }
              );

            return fmt::format_to (out, "]\n");
          }
        , [&] (cli::output::Human const&)
          {
            // \todo fmt::range, fmt::join
            auto out {context.out()};

            value._results.for_each
              ( [&] (auto const& location, auto const& outcome)
                {
                  out = fmt::format_to
                    ( out
                    , "{}: {}\n"
                    , location.path().string()
                    , outcome
                    );
                }
              );

            return out;
          }
        }
      );
  }
}
