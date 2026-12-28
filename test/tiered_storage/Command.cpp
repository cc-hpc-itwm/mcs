// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <asio/local/stream_protocol.hpp>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <mcs/config/gcc/WORKAROUND_MISSING_P2210R2.hpp>
#include <mcs/rpc/ScopedRunningIOContext.hpp>
#include <mcs/testing/UniqTemporaryDirectory.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/testing/syscall/waitpid_retrying_on_interrupt.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/bin/control/FMT/detail/escape_json.hpp>
#include <mcs/tiered_storage/bin/control/Options.hpp>
#include <mcs/tiered_storage/bin/socket_path.hpp>
#include <mcs/tiered_storage/control/Provider.hpp>
#include <mcs/tiered_storage/service/error/failed/Unbacked.hpp>
#include <mcs/util/AbsolutePath.hpp>
#include <mcs/util/FMT/write_file.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/cast.hpp>
#include <mcs/util/command_line/Parsed.hpp>
#include <mcs/util/read/ParseError.hpp>
#include <mcs/util/read_file.hpp>
#include <mcs/util/syscall/lstat.hpp>
#include <memory>
#include <ranges>
#include <spawn.h>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <sys/wait.h>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <unistd.h>
#include <utility>
#include <vector>

namespace
{
  using Protocol = asio::local::stream_protocol;
  using mcs::util::arguments::View;

  TEST (TieredStorageControlCommand, constructs_validated_options)
  {
    using mcs::tiered_storage::bin::control::Options;
    using mcs::tiered_storage::bin::control::schema;
    using mcs::util::command_line::option::Parameter;
    using Multiplicity = Parameter::Multiplicity;
    using Presence = Parameter::Presence;

    static_assert (!std::is_convertible_v<View, Options>);
    static_assert
      ( std::is_constructible_v<Options, mcs::util::command_line::Parsed>
      );
    static_assert (!std::is_constructible_v<Options, View>);

    auto const arguments
      { std::array
        { "status"
        , "--control-path"
        , "/run/mcs/control"
        , "--path"
        , "/mnt/mcs/input"
        }
      };

    auto const options
      { Options
        { View {arguments.data(), arguments.size()}
            .from (1UL).parse
              ( schema()
              . add
                ( Parameter
                    { "path"
                    , Presence::Required{}
                    , Multiplicity::Repeatable{}
                    }
                )
              )
        }
      };

    EXPECT_EQ (options.socket_path(), "/run/mcs/control/socket");
    EXPECT_EQ (fmt::format ("{}", options.output()), "human");
    EXPECT_EQ (options.paths().size(), 1UL);
    EXPECT_TRUE
      ( options.paths().contains
        ( mcs::tiered_storage::artifact::Path
          { mcs::util::AbsolutePath {"/mnt/mcs/input"}
          }
        )
      );

    mcs::testing::require_exception
      ( [&arguments]
        {
          auto const invalid
            { Options
              { View
                  { arguments.data()
                  , arguments.size()
                  }
                  .from (1UL).parse
                    ( schema()
                    )
              }
            };
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ( "unknown option --path"
          )
      );

    auto const optional_options
      { Options
        { View {arguments.data(), arguments.size()}
            .from (1UL).parse
              ( schema()
              . add
                ( Parameter
                    { "path"
                    , Presence::Optional{}
                    , Multiplicity::Repeatable{}
                    }
                )
              )
        }
      };
    EXPECT_EQ (optional_options.paths(), options.paths());

    auto const control_arguments
      { std::array {"status", "--control-path", "/run/mcs/control"}
      };
    auto const absent_optional
      { Options
        { View
            { control_arguments.data()
            , control_arguments.size()
            }
            .from (1UL).parse
              ( schema()
              . add
                ( Parameter
                    { "timeout-milliseconds"
                    , Presence::Optional{}
                    }
                )
              )
        }
      };
    EXPECT_EQ (absent_optional.timeout(), std::chrono::milliseconds::max());

    mcs::testing::require_exception
      ( [&control_arguments]
        {
          auto const invalid
            { Options
              { View
                  { control_arguments.data()
                  , control_arguments.size()
                  }
                  .from (1UL).parse
                    ( schema()
                    . add
                      ( Parameter
                          { "path"
                          , Presence::Required{}
                          , Multiplicity::Repeatable{}
                          }
                      )
                    )
              }
            };
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ( "missing required option --path"
          )
      );
  }

  TEST (TieredStorageControlCommand, options_use_shared_schema_policies)
  {
    using mcs::tiered_storage::bin::control::Options;
    using mcs::tiered_storage::bin::control::schema;
    using mcs::util::command_line::option::Flag;
    using mcs::util::command_line::option::Parameter;
    using Multiplicity = Parameter::Multiplicity;
    using Presence = Parameter::Presence;

    auto const arguments
      { std::array
        { "status"
        , "--control-path=/run/mcs/control"
        , "--output=json"
        , "--flag"
        , "--flag"
        , "--path=/mnt/first"
        , "--path"
        , "/mnt/second"
        }
      };
    auto const options
      { Options
        { View {arguments.data(), arguments.size()}
            .from (1UL).parse
              ( schema()
              . add (Flag {"flag"})
              . add
                ( Parameter
                    { "path"
                    , Presence::Required{}
                    , Multiplicity::Repeatable{}
                    }
                )
              )
        }
      };

    EXPECT_EQ (options.socket_path(), "/run/mcs/control/socket");
    EXPECT_EQ (fmt::format ("{}", options.output()), "json");

    auto const paths {options.paths()};
    EXPECT_EQ (paths.size(), 2UL);
    EXPECT_TRUE
      ( paths.contains
        ( mcs::tiered_storage::artifact::Path
          { mcs::util::AbsolutePath {"/mnt/first"}
          }
        )
      );
    EXPECT_TRUE
      ( paths.contains
        ( mcs::tiered_storage::artifact::Path
          { mcs::util::AbsolutePath {"/mnt/second"}
          }
        )
      );
  }

  TEST (TieredStorageControlCommand, options_preserve_shared_parser_errors)
  {
    using mcs::tiered_storage::bin::control::Options;
    using mcs::tiered_storage::bin::control::schema;

    struct Case
    {
      std::vector<char const*> arguments;
      std::string message;
    };
    std::ranges::for_each
      ( std::array
        { Case
          { .arguments = {"status"}
          , .message = "missing required option --control-path"
          }
        , Case
          { .arguments =
            { "status"
            , "--control-path=/run/control"
            , "--control-path=/run/other"
            }
          , .message = "duplicate option --control-path"
          }
        , Case
          { .arguments =
            { "status"
            , "--control-path=/run/control"
            , "--output=human"
            , "--output=json"
            }
          , .message = "duplicate option --output"
          }
        , Case
          { .arguments =
              {"status", "--control-path=/run/control", "--flag=true"}
          , .message = "flag --flag does not accept a value"
          }
        }
      , [] (Case const& test)
        {
          mcs::testing::require_exception
            ( [&]
              {
                using mcs::util::command_line::option::Flag;
                auto const options
                  { Options
                    { View
                        { test.arguments.data()
                        , test.arguments.size()
                        }
                        .from (1UL).parse
                          ( schema()
                          . add (Flag {"flag"})
                          )
                    }
                  };
              }
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ( test.message
                )
            );
        }
      );
  }

  TEST (TieredStorageControlCommand, protocol_version_formats_revision)
  {
    EXPECT_EQ
      ( fmt::format
        ( "{}"
        , mcs::tiered_storage::control::protocol::Version{}
        )
      , "2026122101"
      );
  }

  TEST (TieredStorageControlCommand, options_parse_path_persistence)
  {
    using mcs::tiered_storage::bin::control::Options;
    using mcs::tiered_storage::bin::control::schema;
    using mcs::util::command_line::option::Parameter;
    using Multiplicity = Parameter::Multiplicity;
    using Presence = Parameter::Presence;

    auto const arguments
      { std::array
        { "produced"
        , "--control-path"
        , "/run/mcs/control"
        , "--path-persistence=/mnt/mcs/first file temporary"
        , "--path-persistence"
        , "/mnt/mcs/second file\tpersistent"
        }
      };

    auto const options
      { Options
        { View {arguments.data(), arguments.size()}
            .from (1UL).parse
              ( schema()
              . add
                ( Parameter
                    { "path-persistence"
                    , Presence::Required{}
                    , Multiplicity::Repeatable{}
                    }
                )
              )
        }
      };

    auto const artifacts {options.artifacts()};
    ASSERT_EQ (artifacts.size(), 2UL);

    EXPECT_EQ
      ( fmt::format
        ( "{}"
        , artifacts.at
          ( mcs::tiered_storage::artifact::Path
            { mcs::util::AbsolutePath {"/mnt/mcs/first file"}
            }
          )
        )
      , "temporary"
      );

    EXPECT_EQ
      ( fmt::format
        ( "{}"
        , artifacts.at
          ( mcs::tiered_storage::artifact::Path
            { mcs::util::AbsolutePath {"/mnt/mcs/second file"}
            }
          )
        )
      , "persistent"
      );
  }

  TEST (TieredStorageControlCommand, options_reject_invalid_path_persistence)
  {
    using mcs::tiered_storage::bin::control::Options;
    using mcs::tiered_storage::bin::control::schema;
    using mcs::util::command_line::option::Parameter;
    using Multiplicity = Parameter::Multiplicity;
    using Presence = Parameter::Presence;

    auto const parse
      { [] (char const* value)
        {
          auto const arguments
            { std::array
              { "wait"
              , "--control-path"
              , "/run/mcs/control"
              , "--path-persistence"
              , value
              }
            };

          auto const options
            { Options
              { View
                  { arguments.data()
                  , arguments.size()
                  }
                  .from (1UL).parse
                    ( schema()
                    . add
                      ( Parameter
                          { "path-persistence"
                          , Presence::Required{}
                          , Multiplicity::Repeatable{}
                          }
                      )
                    )
              }
            };

          return options.artifacts();
        }
      };

    std::ranges::for_each
      ( std::array {"", "file", " temporary", "file ", "file temporary "}
      , [&] (char const* value)
        {
          mcs::testing::require_exception
            ( [&]
              {
                std::ignore = parse (value);
              }
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ( "expected two nonempty fields separated by whitespace"
                )
            );
        }
      );

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = parse ("/mnt/mcs/file bogus");
        }
      , mcs::testing::assert_type_and_what<mcs::util::read::ParseError>
          ( "ParseError:\nbogus\n^\n: expected 'temporary' or 'persistent'"
          )
      );

    auto const duplicates
      { std::array
        { "produced"
        , "--control-path"
        , "/run/mcs/control"
        , "--path-persistence"
        , "/mnt/mcs/file temporary"
        , "--path-persistence"
        , "/mnt/mcs/file persistent"
        }
      };

    auto const options
      { Options
        { View {duplicates.data(), duplicates.size()}
            .from (1UL).parse
              ( schema()
              . add
                ( Parameter
                    { "path-persistence"
                    , Presence::Required{}
                    , Multiplicity::Repeatable{}
                    }
                )
              )
        }
      };

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = options.artifacts();
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ( "duplicate --path-persistence"
          )
      );

    std::ranges::for_each
      ( std::array {"--path", "--persistence"}
      , [] (char const* name)
        {
          auto const arguments
            { std::array
              { "wait"
              , "--control-path"
              , "/run/mcs/control"
              , name
              , "value"
              }
            };

          mcs::testing::require_exception
            ( [&]
              {
                auto const invalid
                  { Options
                    { View
                        { arguments.data()
                        , arguments.size()
                        }
                        .from (1UL).parse
                          ( schema()
                          . add
                            ( Parameter
                                { "path-persistence"
                                , Presence::Required{}
                                , Multiplicity::Repeatable{}
                                }
                            )
                          )
                    }
                  };
              }
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ( fmt::format ("unknown option {}", name)
                )
            );
        }
      );
  }

  TEST (TieredStorageControlCommand, options_parse_timeout)
  {
    using mcs::tiered_storage::bin::control::Options;
    using mcs::tiered_storage::bin::control::schema;

    auto const arguments
      { std::array {"wait", "--control-path", "/run/mcs/control"}
      };
    auto const options
      { Options
        { View {arguments.data(), arguments.size()}
            .from (1UL).parse
              ( schema()
              )
        }
      };
    EXPECT_EQ (options.timeout(), std::chrono::milliseconds::max());

    auto const check
      { [] (char const* value, auto verify)
        {
          using mcs::util::command_line::option::Parameter;
          using Presence = Parameter::Presence;

          auto const attached
            { fmt::format ("--timeout-milliseconds={}", value)
            };

          auto timeout_arguments
            { std::vector<char const*>
              { "wait"
              , "--control-path"
              , "/run/mcs/control"
              }
            };

          if (std::string_view {value}.starts_with ("--"))
          {
            timeout_arguments.emplace_back (attached.c_str());
          }
          else
          {
            timeout_arguments.emplace_back ("--timeout-milliseconds");
            timeout_arguments.emplace_back (value);
          }

          auto const parsed
            { Options
              { View
                  { timeout_arguments.data()
                  , timeout_arguments.size()
                  }
                  .from (1UL).parse
                    ( schema()
                    . add
                      ( Parameter
                          { "timeout-milliseconds"
                          , Presence::Optional{}
                          }
                      )
                    )
              }
            };
          verify (parsed);
        }
      };

    using Count = std::chrono::milliseconds::rep;
    using UnsignedCount = std::make_unsigned_t<Count>;
    auto const maximum {std::numeric_limits<Count>::max()};

    struct ValidTimeout
    {
      std::string input;
      std::chrono::milliseconds expected{};
    };

    std::ranges::for_each
      ( std::array
        { ValidTimeout
          { .input = "0"
          , .expected = std::chrono::milliseconds {0}
          }
        , ValidTimeout
          { .input = " 1"
          , .expected = std::chrono::milliseconds {1}
          }
        , ValidTimeout
          { .input = "\t1"
          , .expected = std::chrono::milliseconds {1}
          }
        , ValidTimeout
          { .input = "0007"
          , .expected = std::chrono::milliseconds {7}
          }
        , ValidTimeout
          { .input = "10000"
          , .expected = std::chrono::milliseconds {10000}
          }
        , ValidTimeout
          { .input = fmt::format ("{}", maximum)
          , .expected = std::chrono::milliseconds {maximum}
          }
        , ValidTimeout
          { .input = fmt::format ("{}", maximum - 1)
          , .expected = std::chrono::milliseconds {maximum - 1}
          }
        }
      , [&] (ValidTimeout const& value)
        {
          check ( value.input.c_str()
                , [&] (Options const& parsed)
                  {
                    EXPECT_EQ (parsed.timeout(), value.expected);
                  }
                );
        }
      );

    auto signed_overflow {fmt::format ("{}", maximum)};
    ++signed_overflow.back();

    auto unsigned_overflow
      { fmt::format ("{}", std::numeric_limits<UnsignedCount>::max())
      };
    ++unsigned_overflow.back();

    std::ranges::for_each
      ( std::array<std::string, 14>
        { "-1"
        , "-0"
        , "-0000"
        , ""
        , "1ms"
        , "999999999999999999999999999999"
        , "1 "
        , "+1"
        , "- 0"
        , "0x10"
        , "1\n"
        , "--0"
        , signed_overflow
        , unsigned_overflow
        }
      , [&] (std::string const& value)
        {
          check (value.c_str()
            , [] (Options const& parsed)
              {
                mcs::testing::require_exception
                  ( [&parsed]
                    {
                      std::ignore = parsed.timeout();
                    }
                  , mcs::testing::assert_type_and_what
                      <std::invalid_argument>
                      ( "--timeout-milliseconds must be"
                        " a non-negative integer"
                      )
                  );
              }
            );
        }
      );

    check
      ( "-1"
      , [] (Options const& parsed)
        {
          mcs::testing::require_exception
            ( [&parsed]
              {
                std::ignore = parsed.timeout();
              }
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ( "--timeout-milliseconds must be a non-negative integer"
                )
            , mcs::testing::assert_type<mcs::util::read::ParseError>()
            );
        }
      );

    check
      ( signed_overflow.c_str()
      , [] (Options const& parsed)
        {
          mcs::testing::require_exception
            ( [&parsed]
              {
                std::ignore = parsed.timeout();
              }
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ( "--timeout-milliseconds must be a non-negative integer"
                )
            , mcs::testing::assert_type<mcs::util::CastOutOfRange>()
            );
        }
      );
  }

  TEST (TieredStorageControlCommand, escapes_json_strings)
  {
    EXPECT_EQ
      ( mcs::tiered_storage::bin::control::FMT::detail::escape_json
          ( "quote\" slash\\ newline\n control\001 utf8-\xc3\xa4"
          )
      , R"(quote\" slash\\ newline\n control\u0001 utf8-ä)"
      );
  }

  TEST (TieredStorageControlCommand, correlation_id_requires_bounded_utf8)
  {
    using mcs::tiered_storage::service::wait::CorrelationID;

    static_assert (!std::is_default_constructible_v<CorrelationID>);

    auto const valid {std::string (252UL, 'x') + "\xf0\x9f\x8c\x8d"};
    EXPECT_EQ (CorrelationID {valid}.value(), valid);

    std::ranges::for_each
      ( std::array
        { std::string{}
        , std::string (257UL, 'x')
        , std::string {"\xc0\xaf"}
        , std::string {"\xed\xa0\x80"}
        , std::string {"\xf0\x9f"}
        , std::string {"\xf4\x90\x80\x80"}
        }
      , [] (std::string const& invalid)
        {
          mcs::testing::require_exception
            ( [&]
              {
                std::ignore = CorrelationID {invalid};
              }
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ("correlation ID must contain 1 to 256 bytes of valid UTF-8")
            );
        }
      );
  }

  struct ControlResult
  {
    int exit_status;
    std::string output;
    std::string diagnostic;
  };

  [[nodiscard]] auto run_control
    ( std::string_view group
    , std::string_view command
    , std::initializer_list<std::string_view> options = {}
    ) -> ControlResult
  {
    auto arguments
      { std::vector<std::string> {MCS_TEST_TIERED_STORAGE_CONTROL}
      };
    arguments.emplace_back (group);
    arguments.emplace_back (command);
    std::ranges::for_each
      ( options
      , [&] (std::string_view option)
        {
          arguments.emplace_back (option);
        }
      );

    auto pointers {std::vector<char*>{}};
    pointers.reserve (arguments.size() + 1U);
    std::ranges::transform
      ( arguments
      , std::back_inserter (pointers)
      , [] (std::string& argument) noexcept
        {
          return argument.data();
        }
      );
    pointers.emplace_back (nullptr);

    testing::internal::CaptureStdout();
    testing::internal::CaptureStderr();
    auto process {pid_t{}};
    auto const error
      { ::posix_spawn
        ( &process
        , pointers.front()
        , nullptr
        , nullptr
        , pointers.data()
        , environ
        )
      };

    auto status {0};
    if (error == 0)
    {
      std::ignore = mcs::testing::syscall::waitpid_retrying_on_interrupt
        (process, &status, 0);
    }

    auto output {testing::internal::GetCapturedStdout()};
    auto diagnostic {testing::internal::GetCapturedStderr()};
    if (error != 0)
    {
      throw std::system_error
        {error, std::generic_category(), "spawn tiered-storage control"};
    }

    if (!WIFEXITED (status))
    {
      throw std::runtime_error
        {"tiered-storage control did not exit normally"};
    }

    return ControlResult
      { .exit_status = WEXITSTATUS (status)
      , .output = std::move (output)
      , .diagnostic = std::move (diagnostic)
      };
  }

  TEST (TieredStorageControlCommand, every_command_provides_help)
  {
    auto const check
      { [] (char const* group, char const* name, bool has_persistence)
        {
          auto const help {run_control (group, name, {"--help"})};
          ASSERT_EQ (help.exit_status, EXIT_SUCCESS) << help.diagnostic;
          auto const& frontend_output {help.output};

          std::ranges::for_each
            ( std::array {"-h", "--help"}
            , [&] (char const* flag)
              {
                auto const result
                  {run_control (group, name, {"--invalid", flag, "extra"})};
                EXPECT_EQ (result.exit_status, EXIT_SUCCESS)
                  << result.diagnostic;
                EXPECT_EQ (result.output, frontend_output);
              }
            );

          auto const validate
            { [name, has_persistence] (std::string const& output)
              {
                EXPECT_EQ (output.find (';'), std::string::npos);
                EXPECT_TRUE
                  ( std::ranges::all_of
                    ( output | std::views::split ('\n')
                    , [] (auto const& line) noexcept
                      {
                        return std::ranges::distance (line) <= 75;
                      }
                    )
                  );
                EXPECT_NE (output.find ("Usage:"), std::string::npos);
                EXPECT_EQ (output.find ("\nHelp:\n"), std::string::npos);
                EXPECT_NE (output.find (name), std::string::npos);
                EXPECT_NE (output.find ("Options:"), std::string::npos);
                EXPECT_NE
                  ( output.find
                      ( "--control-path DIRECTORY        Control directory."
                      )
                  , std::string::npos
                  );
                EXPECT_NE
                  ( output.find ("--output FORMAT"), std::string::npos
                  );
                EXPECT_NE (output.find ("Values:"), std::string::npos);
                auto const options {output.find ("\nOptions:\n")};
                auto const values {output.find ("\nValues:\n")};
                ASSERT_NE (options, std::string::npos);
                ASSERT_NE (values, std::string::npos);
                for (auto const line : std::string_view {output}
                     .substr (options, values - options)
                     | std::views::split ('\n')
                    )
                {
#if defined (MCS_CONFIG_GCC_WORKAROUND_MISSING_P2210R2)
                  auto text {std::string{}};
                  std::ranges::copy (line, std::back_inserter (text));
#else
                  auto const text {std::string (line.begin(), line.end())};
#endif
                  if (text.starts_with ("  --"))
                  {
                    auto const gap {text.find ("  ", 2)};
                    if (gap != std::string::npos)
                    {
                      EXPECT_EQ (text.find_first_not_of (' ', gap), 34U)
                        << text;
                    }
                  }
                }

                if (  name == std::string_view {"produced"}
                   || name == std::string_view {"evict"}
                   || name == std::string_view {"forget"}
                   || name == std::string_view {"status"}
                   || name == std::string_view {"start"}
                   )
                {
                  EXPECT_NE
                    ( output.find ("Absolute path below the local mount.")
                    , std::string::npos
                    );

                  auto const example {output.find ("\nExample:\n")};
                  ASSERT_NE (example, std::string::npos);

                  auto const path_option
                    { has_persistence
                      ? std::string_view {"--path-persistence '"}
                      : std::string_view {"--path "}
                    };
                  EXPECT_NE
                    ( output.find (path_option, example)
                    , std::string::npos
                    );
                  EXPECT_TRUE
                    ( std::ranges::all_of
                      ( std::string_view {output}.substr (example)
                        | std::views::split (path_option)
                        | std::views::drop (1)
                      , [] (auto const& argument) noexcept
                        {
                          auto const prefix {std::string_view {"/mnt/mcs/"}};

                          return std::ranges::equal
                            ( argument | std::views::take (prefix.size())
                            , prefix
                            );
                        }
                      )
                    );
                }

                EXPECT_NE
                  ( output.find
                      ( "FORMAT                          'human' or 'json'"
                      )
                  , std::string::npos
                  );

                if (has_persistence)
                {
                  EXPECT_NE
                    ( output.find ("--path-persistence 'PATH SPAN'")
                    , std::string::npos
                    );
                  EXPECT_NE
                    ( output.find
                        ( "SPAN                            "
                          "'temporary' or 'persistent'"
                        )
                    , std::string::npos
                    );
                }

                if (std::string_view {name} == "abort")
                {
                  EXPECT_NE (output.find ("Discard queued exports")
                    , std::string::npos
                    );
                  EXPECT_EQ
                    ( output.find ("Abort the service"), std::string::npos
                    );
                }

                if ( std::string_view {name} == "abort"
                   || std::string_view {name} == "finalize"
                   )
                {
                  EXPECT_NE
                    ( output.find ("The daemon remains running")
                    , std::string::npos
                    );
                  EXPECT_NE
                    ( output.find ("FUSE provider: unmount with fusermount3")
                    , std::string::npos
                    );
                  EXPECT_NE
                    ( output.find ("Directory provider: send SIGTERM")
                    , std::string::npos
                    );
                }

                EXPECT_NE (output.find ("Example:"), std::string::npos);
              }
            };

          validate (frontend_output);

          auto const frontend_invocation
            { fmt::format ("mcs_tiered_storage_control {} {}", group, name)
            };
          EXPECT_NE (frontend_output.find (frontend_invocation + " OPTIONS")
            , std::string::npos
            );

          auto const example {frontend_output.find ("\nExample:\n")};
          ASSERT_NE (example, std::string::npos);
          EXPECT_NE
            ( frontend_output.find (frontend_invocation, example)
            , std::string::npos
            );
          EXPECT_NE
            ( frontend_output.find ("--control-path", example)
            , std::string::npos
            );
          if (std::string_view {name} == "start")
          {
            EXPECT_NE (frontend_output.find ("--correlation-id ", example)
              , std::string::npos
              );
          }
          if (std::string_view {name} == "cancel")
          {
            EXPECT_NE (frontend_output.find ("--wait-id \"$WAIT_ID\"", example)
              , std::string::npos
              );
          }
          if (std::string_view {group} == "service")
          {
            EXPECT_EQ (frontend_output.find ("fusermount3", example)
              , std::string::npos
              );
          }
        }
      };

    check ("service", "abort", false);
    check ("artifact", "evict", false);
    check ("service", "finalize", false);
    check ("artifact", "forget", false);
    check ("artifact", "list", false);
    check ("artifact", "produced", true);
    check ("artifact", "status", false);
    check ("wait", "start", true);
    check ("wait", "list", false);
    check ("wait", "cancel", false);
  }

  TEST (TieredStorageControlCommand, control_executable_uses_json_schema)
  {
    using mcs::tiered_storage::configuration::Backing;
    using mcs::tiered_storage::configuration::Mountpoint;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"TieredStorageCommand"}
      };
    auto const mount {temporary.path() / "mount"};
    auto const backing {temporary.path() / "backing"};
    std::filesystem::create_directories (mount);
    std::filesystem::create_directories (backing);

    auto const artifact {mount / "artifact"};
    auto const second {mount / "second"};
    std::ignore = mcs::util::FMT::write_file (artifact, "data");
    std::ignore = mcs::util::FMT::write_file (second, "more data");

    auto service
      { mcs::tiered_storage::Service
        { mcs::tiered_storage::Configuration
          { Mountpoint {mount}
          , Backing {backing}
          }
        }
      };
    auto context
      { mcs::rpc::ScopedRunningIOContext
        { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {2U}
        }
      };

    auto const control_path {temporary.path() / "control"};
    std::filesystem::create_directory (control_path);

    auto provider
      { mcs::tiered_storage::control::Provider<Protocol>
        { context
        , Protocol::endpoint
          { mcs::tiered_storage::bin::socket_path (control_path)
          }
        , std::addressof (service)
        }
      };

    auto const control_path_string {control_path.string()};
    auto const artifact_string {artifact.string()};
    auto const second_string {second.string()};
    auto const artifact_temporary {artifact_string + " temporary"};
    auto const second_temporary {second_string + " temporary"};
    auto const artifact_persistent {artifact_string + " persistent"};
    auto const produced
      { run_control
        ( "artifact", "produced"
        , { "--control-path", control_path_string
          , "--path-persistence", artifact_temporary
          , "--path-persistence", second_temporary
          , "--output", "json"
          }
        )
      };

    EXPECT_EQ (produced.exit_status, EXIT_SUCCESS) << produced.diagnostic;

    auto const& produced_output {produced.output};
    ASSERT_GE (produced_output.size(), 2UL);
    EXPECT_EQ (produced_output.front(), '[');
    EXPECT_EQ (produced_output.substr (produced_output.size() - 2), "]\n");
    EXPECT_NE (produced_output.find (artifact_string), std::string::npos);
    EXPECT_NE (produced_output.find (second_string), std::string::npos);

    auto const conflict
      { run_control
        ( "artifact", "produced"
        , { "--control-path", control_path_string
          , "--path-persistence", artifact_persistent
          , "--output", "json"
          }
        )
      };
    EXPECT_EQ (conflict.exit_status, EXIT_FAILURE) << conflict.diagnostic;

    auto const& conflict_output {conflict.output};
    EXPECT_NE
      ( conflict_output.find (R"("type":"artifact_conflict")")
      , std::string::npos
      );
    EXPECT_NE
      ( conflict_output.find
          ( "\"path\":\"" + artifact_string
            + "\",\"persistence\":\"temporary\""
          )
      , std::string::npos
      );

    auto const status
      { [&] (std::string_view format)
        {
          return run_control
            ( "artifact", "status"
            , { "--control-path", control_path_string
              , "--path", artifact_string, "--path", second_string
              , "--output", format
              }
            );
        }
      };

    auto const json {status ("json")};
    EXPECT_EQ (json.exit_status, EXIT_SUCCESS) << json.diagnostic;

    auto const& status_output {json.output};
    EXPECT_NE (status_output.find (artifact_string), std::string::npos);
    EXPECT_NE (status_output.find (second_string), std::string::npos);
    EXPECT_NE
      ( status_output.find
          ( R"("state":"local_temporary","error":null)"
          )
      , std::string::npos
      );

    auto const human {status ("human")};
    EXPECT_EQ (human.exit_status, EXIT_SUCCESS) << human.diagnostic;
    auto const& human_output {human.output};
    EXPECT_NE (human_output.find (artifact_string), std::string::npos);
    EXPECT_NE (human_output.find (second_string), std::string::npos);
    EXPECT_NE
      ( human_output.find ("status persistence=temporary")
      , std::string::npos
      );
    EXPECT_NE
      ( human_output.find ("state=local_temporary")
      , std::string::npos
      );
    EXPECT_EQ (human_output.find ("error=none"), std::string::npos);

    auto const unknown_string {(mount / "unknown").string()};
    auto const unknown
      { run_control
        ( "artifact", "status"
        , { "--control-path", control_path_string, "--path", unknown_string
          , "--output", "json"
          }
        )
      };
    EXPECT_EQ (unknown.exit_status, EXIT_FAILURE) << unknown.diagnostic;

    auto const& unknown_output {unknown.output};
    EXPECT_NE (unknown_output.find (unknown_string), std::string::npos);
    EXPECT_NE (unknown_output.find (R"("unknown":{})"), std::string::npos);

    auto const check_success
      { [] (ControlResult const& result)
        {
          EXPECT_EQ (result.exit_status, EXIT_SUCCESS) << result.diagnostic;
          EXPECT_FALSE (result.output.empty());
        }
      };

    check_success
      ( run_control
        ( "wait", "start"
        , { "--control-path", control_path_string
          , "--path-persistence", artifact_temporary, "--output", "json"
          }
        )
      );

    auto const evict
      { [&]
        {
          return run_control
            ( "artifact", "evict"
            , { "--control-path", control_path_string
              , "--path", artifact_string, "--output", "json"
              }
            );
        }
      };

    check_success (evict());
    check_success (evict());

    std::initializer_list<std::string_view> const service_options
      {"--control-path", control_path_string, "--output", "json"};
    check_success (run_control ("service", "finalize", service_options));
    check_success (run_control ("service", "abort", service_options));
  }

  TEST (TieredStorageControlCommand, wait_reports_backing_type_mismatches)
  {
    using mcs::tiered_storage::configuration::Backing;
    using mcs::tiered_storage::configuration::Mountpoint;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"TieredStorageWaitType"}
      };
    auto const mount {temporary.path() / "mount"};
    auto const backing {temporary.path() / "backing"};
    auto const control {temporary.path() / "control"};
    std::ignore = std::filesystem::create_directory (mount);
    std::ignore = std::filesystem::create_directories (backing / "leaf");
    std::ignore = std::filesystem::create_directory (control);
    std::ignore = mcs::util::FMT::write_file (backing / "parent", "file");

    auto service
      { mcs::tiered_storage::Service
        { mcs::tiered_storage::Configuration
          { Mountpoint {mount}
          , Backing {backing}
          }
        }
      };

    auto context
      { mcs::rpc::ScopedRunningIOContext
        { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {2U}
        }
      };
    auto provider
      { mcs::tiered_storage::control::Provider<Protocol>
        { context
        , Protocol::endpoint
          { mcs::tiered_storage::bin::socket_path (control)
          }
        , std::addressof (service)
        }
      };

    auto const check
      { [&] ( std::string_view relative
            , std::string_view offending
            , std::string_view expected
            )
        {
          auto const location {backing / offending};
          auto const status {mcs::util::syscall::lstat (location.c_str())};

          auto const result
            { run_control
              ( "wait", "start"
              , { "--control-path", control.string()
                , "--path-persistence", (mount / relative).string()
                  + " persistent"
                , "--timeout-milliseconds", "0", "--output", "json"
                }
              )
            };

          EXPECT_EQ (result.exit_status, EXIT_FAILURE) << result.diagnostic;
          EXPECT_NE
            ( result.output.find
                ( fmt::format
                  ( R"("type":"file_type_mismatch","expected":"{}","mode":{})"
                  , expected
                  , status.st_mode
                  )
                )
            , std::string::npos
            ) << result.output
            ;

          EXPECT_NE
            ( result.output.find
                (fmt::format (R"("location":"{}")", location.string()))
            , std::string::npos
            ) << result.output
            ;
        }
      };

    check ("leaf", "leaf", "regular_file");
    check ("parent/child", "parent", "directory");
  }

  TEST (TieredStorageControlCommand, retry_recovers_export_over_rpc)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::configuration::Backing;
    using mcs::tiered_storage::configuration::Mountpoint;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"TieredStorageRetryCommand"}
      };
    auto const mount {temporary.path() / "mount"};
    auto const backing {temporary.path() / "backing"};
    std::ignore = std::filesystem::create_directories (mount / "blocked");
    std::ignore = std::filesystem::create_directory (backing);

    auto const path {Path {mount / "blocked/data"}};
    auto const persistence {Persistence {Persistent{}}};
    std::ignore = mcs::util::FMT::write_file (path.path(), "content");
    std::ignore = mcs::util::FMT::write_file (backing / "blocked", "not a directory");

    auto service
      { mcs::tiered_storage::Service
        { mcs::tiered_storage::Configuration
          { Mountpoint {mount}
          , Backing {backing}
          }
        }
      };
    ASSERT_TRUE (service.produced ({{path, persistence}}).success());

    mcs::testing::require_exception
      ( [&]
        {
          service.finalize();
        }
      , mcs::testing::Assert
          < mcs::tiered_storage::service::error::failed::Unbacked
          >
          { [&] (auto const& failure)
            {
              ASSERT_EQ (failure.paths().size(), 1UL);
              EXPECT_EQ (failure.paths().front(), path);
            }
          }
      );

    ASSERT_TRUE (std::filesystem::remove (backing / "blocked"));

    auto context
      { mcs::rpc::ScopedRunningIOContext
        { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {2U}
        }
      };

    auto const control {temporary.path() / "control"};
    std::ignore = std::filesystem::create_directory (control);

    auto provider
      { mcs::tiered_storage::control::Provider<Protocol>
        { context
        , Protocol::endpoint
          { mcs::tiered_storage::bin::socket_path (control)
          }
        , std::addressof (service)
        }
      };

    auto const control_string {control.string()};
    auto const artifact_string {path.path().string() + " persistent"};
    auto const result
      { run_control
        ( "artifact", "produced"
        , { "--control-path", control_string
          , "--path-persistence", artifact_string
          , "--retry", "--output", "json"
          }
        )
      };

    EXPECT_EQ (result.exit_status, EXIT_SUCCESS) << result.diagnostic;
    EXPECT_NE
      ( result.output.find ("local_dirty")
      , std::string::npos
      ) << result.output
      ;
    service.finalize();

    EXPECT_EQ (mcs::util::read_file (backing / "blocked/data"), "content");
  }

  TEST (TieredStorageControlCommand, list_rejects_path)
  {
    auto const result
      { run_control
        ( "artifact", "list"
        , {"--control-path=/run/control", "--path=/mnt/data"}
        )
      };

    EXPECT_EQ (result.exit_status, EXIT_FAILURE);
    EXPECT_NE
      ( result.diagnostic.find ("unknown option --path")
      , std::string::npos
      ) << result.diagnostic;
  }

  TEST (TieredStorageControlCommand, every_command_requires_control_path)
  {
    struct Command
    {
      std::string_view group;
      std::string_view name;
    };

    std::ranges::for_each
      ( std::array
        { Command {.group = "service", .name = "abort"}
        , Command {.group = "service", .name = "finalize"}
        , Command {.group = "artifact", .name = "evict"}
        , Command {.group = "artifact", .name = "forget"}
        , Command {.group = "artifact", .name = "list"}
        , Command {.group = "artifact", .name = "produced"}
        , Command {.group = "artifact", .name = "status"}
        , Command {.group = "wait", .name = "start"}
        , Command {.group = "wait", .name = "list"}
        , Command {.group = "wait", .name = "cancel"}
        }
      , [] (Command const& command)
        {
          SCOPED_TRACE (fmt::format ("{} {}", command.group, command.name));

          auto const missing {run_control (command.group, command.name)};
          EXPECT_EQ (missing.exit_status, EXIT_FAILURE);
          EXPECT_NE
            ( missing.diagnostic.find
              ( "missing required option --control-path"
              )
            , std::string::npos
            ) << missing.diagnostic
            ;

          auto const legacy
            { run_control (command.group, command.name, {"--socket", "old"})
            };
          EXPECT_EQ (legacy.exit_status, EXIT_FAILURE);
          EXPECT_NE
            ( legacy.diagnostic.find ("unknown option --socket")
            , std::string::npos
            ) << legacy.diagnostic
            ;
        }
      );
  }
}
