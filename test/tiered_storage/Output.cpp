// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <iterator>
#include <mcs/testing/require_exception.hpp>
#include <mcs/tiered_storage/bin/control/FMT/Result.hpp>
#include <mcs/tiered_storage/bin/control/FMT/Success.hpp>
#include <mcs/tiered_storage/bin/control/FMT/detail/escape_json.hpp>
#include <mcs/tiered_storage/bin/control/Options.hpp>
#include <mcs/tiered_storage/bin/control/Output.hpp>
#include <mcs/util/AbsolutePath.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/command_line/Parsed.hpp>
#include <mcs/util/read/ParseError.hpp>
#include <mcs/util/read/read.hpp>
#include <service/detail/ResultFactory.hpp>
#include <stdexcept>
#include <string>
#include <tuple>

namespace
{
  TEST (TieredStorageOutput, json_preserves_valid_utf8)
  {
    auto const value {std::string {"utf8-\xc3\xa4"}};

    EXPECT_EQ
      ( mcs::tiered_storage::bin::control::FMT::detail::escape_json (value)
      , value
      );
  }

  TEST (TieredStorageOutput, json_rejects_invalid_utf8)
  {
    mcs::testing::require_exception
      ( []
        {
          std::ignore =
            mcs::tiered_storage::bin::control::FMT::detail::escape_json
              ( std::string {"invalid-\xff"}
              );
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ("JSON strings must contain valid UTF-8")
      );
  }

  TEST (TieredStorageOutput, formats_results_and_success)
  {
    auto const check
      { [] (char const* format, std::string const& expected)
        {
          namespace control = mcs::tiered_storage::bin::control;
          using mcs::tiered_storage::service::detail::ResultFactory;

          auto const arguments
            { std::array
              { "status"
              , "--control-path", "/run/mcs/control"
              , "--output", format
              }
            };
          auto const options
            { control::Options
              { mcs::util::arguments::View
                { arguments.data()
                , arguments.size()
                }
                  .from (1UL).parse
                    ( control::schema()
                    )
              }
            };
          auto results {ResultFactory::make_results()};

          EXPECT_EQ
            ( fmt::format
              ( "{}", control::FMT::Result {results, options}
              )
            , format == std::string {"json"} ? "[]\n" : ""
            );
          ResultFactory::add
            ( results
            , mcs::tiered_storage::artifact::Path
              { mcs::util::AbsolutePath {"/mnt/mcs/input"}
              }
            , ResultFactory::make_timed_out()
            );
          auto const result {control::FMT::Result {results, options}};
          EXPECT_EQ (fmt::format ("{}", result), expected);

          auto destination {std::string{}};
          std::ignore = fmt::format_to
            ( std::back_inserter (destination)
            , "before {}after"
            , result
            );
          EXPECT_EQ (destination, "before " + expected + "after");

          auto const success {control::FMT::Success {options}};
          EXPECT_EQ (fmt::format ("{}", success)
            , format == std::string {"json"} ? R"({"ok":true})" : "ok"
            );
          destination.clear();
          std::ignore = fmt::format_to
            ( std::back_inserter (destination)
            , "before {} after"
            , success
            );
          EXPECT_EQ
            ( destination
            , format == std::string {"json"}
              ? "before {\"ok\":true} after"
              : "before ok after"
            );
        }
      };

    check
      ( "json"
      , R"([{"location":"/mnt/mcs/input","outcome":{"timed_out":{}}}])"
        "\n"
      );
    check ("human", "/mnt/mcs/input: timed_out\n");
  }

  TEST (TieredStorageOutput, formats_and_reads)
  {
    using mcs::tiered_storage::bin::control::Output;
    using mcs::tiered_storage::bin::control::output::Human;
    using mcs::tiered_storage::bin::control::output::Json;

    struct Case
    {
      Output output;
      std::string text;
    };
    auto const values
      { std::array
        { Case {.output = Output {Human{}}, .text = "human"}
        , Case {.output = Output {Json{}}, .text = "json"}
        }
      };

    std::ranges::for_each
      ( values
      , [] (Case const& value)
        {
          EXPECT_EQ (fmt::format ("{}", value.output), value.text);
          EXPECT_EQ
            ( fmt::format
                ( "{}"
                , mcs::util::read::read<Output> (value.text)
                )
            , value.text
            );
        }
      );
  }

  TEST (TieredStorageOutput, rejects_unknown_value)
  {
    using mcs::tiered_storage::bin::control::Output;

    mcs::testing::require_exception
      ( []
        {
          std::ignore = mcs::util::read::read<Output> ("xml");
        }
      , mcs::testing::assert_type_and_what<mcs::util::read::ParseError>
          ( "ParseError:\nxml\n^\n: expected 'human' or 'json'"
          )
      );
  }
}
