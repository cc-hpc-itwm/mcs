// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <asio/local/stream_protocol.hpp>
#include <cstdlib>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <iterator>
#include <mcs/rpc/ScopedRunningIOContext.hpp>
#include <mcs/tiered_storage/bin/control/FMT/Result.hpp>
#include <mcs/tiered_storage/bin/control/FMT/Success.hpp>
#include <mcs/tiered_storage/bin/control/FMT/detail/escape_json.hpp>
#include <mcs/tiered_storage/bin/control/Options.hpp>
#include <mcs/tiered_storage/control/Client.hpp>
#include <mcs/util/ASIO/Connectable.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/command_line/Parsed.hpp>
#include <mcs/util/command_line/Schema.hpp>
#include <mcs/util/main.hpp>
#include <mcs/util/overloaded.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <variant>
#include <vector>

namespace
{
  namespace control = mcs::tiered_storage::bin::control;
  namespace option = control::option;
  namespace tiered_storage = mcs::tiered_storage;
  using mcs::util::arguments::View;

  struct Connection
  {
    using Client
      = tiered_storage::control::Client<asio::local::stream_protocol>
      ;

    [[nodiscard]] explicit Connection (control::Options const& options)
      : _client
        { _context
        , mcs::util::ASIO::make_connectable
          ( asio::local::stream_protocol::endpoint {options.socket_path()}
          )
        }
    {}

    [[nodiscard]] auto client() -> Client&
    {
      return _client;
    }

  private:
    mcs::rpc::ScopedRunningIOContext _context
      { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {1U}
      };

    Client _client;
  };

  [[nodiscard]] auto parse_options
    ( View arguments
    , mcs::util::command_line::Schema const& schema = control::schema()
    ) -> control::Options
  {
    return control::Options {arguments.parse (schema)};
  }

  [[nodiscard]] auto print_results
    ( tiered_storage::service::Results const& results
    , control::Options const& options
    ) -> int
  {
    options.output().visit
      ( mcs::util::overloaded
        { [&] (auto const&)
          {
            fmt::print ("{}", control::FMT::Result {results, options});
          }
        }
      );

    return results.success() ? EXIT_SUCCESS : EXIT_FAILURE;
  }

  namespace artifact
  {
    [[nodiscard]] auto produced_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control artifact produced OPTIONS

Register immutable artifacts produced on this node and schedule exports
for persistent artifacts. Does not wait for export completion.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} 'PATH SPAN'
                                  Absolute path below the local mount.
                                  Required and repeatable. Split at the
                                  last whitespace. Paths may have spaces.
  --{2} FORMAT                 Output format. Default: 'human'.
  --{3}                         Retry existing persistent artifacts only.
                                  Allowed after failed finalization.

Values:
  SPAN                            'temporary' or 'persistent'
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control artifact produced \
    --{0} /run/mcs/control \
    --{1} '/mnt/mcs/output.dat persistent' \
    --{2} json
)"
          , option::control_path
          , option::path_persistence
          , option::output
          , option::retry
          )
        };

      return text;
    }

    [[nodiscard]] auto produced (View args) -> int
    {
      auto const options
        { parse_options
          ( args
          , control::schema()
          . add (option::path_persistence)
          . add (option::retry)
          )
        };

      auto connection {Connection {options}};

      auto const results
        { connection.client().artifact().produced
          ( options.artifacts()
          , options.retry()
          )
        };

      return print_results (results, options);
    }

    [[nodiscard]] auto evict_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control artifact evict OPTIONS

Remove local artifacts. Temporary artifacts are permanently deleted.
Persistent artifacts wait for export. Retrieve them with 'wait start'.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} PATH                     Absolute path below the local mount.
                                  Required and repeatable.
  --{2} FORMAT                 Output format. Default: 'human'.

Values:
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control artifact evict \
    --{0} /run/mcs/control \
    --{1} /mnt/mcs/input-a.dat \
    --{1} /mnt/mcs/input-b.dat \
    --{2} json
)"
          , option::control_path
          , option::path
          , option::output
          )
        };

      return text;
    }

    [[nodiscard]] auto evict (View args) -> int
    {
      auto const options
        { parse_options
          ( args
          , control::schema()
          . add (option::path)
          )
        };

      auto connection {Connection {options}};

      auto const results
        { connection.client().artifact().evict (options.paths())
        };

      return print_results (results, options);
    }

    [[nodiscard]] auto forget_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control artifact forget OPTIONS

Permanently delete registered local and shared backing copies.
Stop all consumers and transfers on other nodes first. Their local
copies and catalogs are not affected.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} PATH                     Absolute path below the local mount.
                                  Required and repeatable.
  --{2} FORMAT                 Output format. Default: 'human'.

Values:
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control artifact forget \
    --{0} /run/mcs/control \
    --{1} /mnt/mcs/input-a.dat \
    --{1} /mnt/mcs/input-b.dat \
    --{2} json
)"
          , option::control_path
          , option::path
          , option::output
          )
        };

      return text;
    }

    [[nodiscard]] auto forget (View args) -> int
    {
      auto const options
        { parse_options
          ( args
          , control::schema()
          . add (option::path)
          )
        };

      auto connection {Connection {options}};

      auto const results
        { connection.client().artifact().forget (options.paths())
        };

      return print_results (results, options);
    }

    [[nodiscard]] auto status_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control artifact status OPTIONS

Report the current state of one or more artifacts.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} PATH                     Absolute path below the local mount.
                                  Required and repeatable.
  --{2} FORMAT                 Output format. Default: 'human'.

Values:
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control artifact status \
    --{0} /run/mcs/control \
    --{1} /mnt/mcs/output.dat \
    --{2} json
)"
          , option::control_path
          , option::path
          , option::output
          )
        };

      return text;
    }

    [[nodiscard]] auto status (View args) -> int
    {
      auto const options
        { parse_options
          ( args
          , control::schema()
          . add (option::path)
          )
        };

      auto connection {Connection {options}};

      auto const results
        { connection.client().artifact().status (options.paths())
        };

      return print_results (results, options);
    }

    [[nodiscard]] auto list_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control artifact list OPTIONS

List the artifacts known to this service, including released artifacts.
Does not scan local or backing storage.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} FORMAT                 Output format. Default: 'human'.

Values:
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control artifact list \
    --{0} /run/mcs/control \
    --{1} json
)"
          , option::control_path
          , option::output
          )
        };

      return text;
    }

    [[nodiscard]] auto list (View args) -> int
    {
      auto const options {parse_options (args)};

      auto connection {Connection {options}};

      auto const results {connection.client().artifact().list()};

      return print_results (results, options);
    }
  }

  namespace wait
  {
    [[nodiscard]] auto quote_json (std::string_view value) -> std::string
    {
      return fmt::format
        ( "\"{}\"", control::FMT::detail::escape_json (value)
        );
    }

    [[nodiscard]] auto describe
      ( tiered_storage::service::wait::Status const& wait
      , bool json
      ) -> std::string
    {
      auto const label {quote_json (wait.correlation_id().value())};
      auto const timeout {wait.timeout()};
      auto paths {std::vector<std::string>{}};
      paths.reserve (wait.pending().size());

      std::ranges::for_each
        ( wait.pending()
        , [&] (auto const& entry)
          {
            auto const path {entry.first.path().string()};
            auto const location {quote_json (path)};
            paths.emplace_back
              ( json
                ? fmt::format
                  ( R"({{"path":{},"persistence":"{}"}})"
                  , location, entry.second
                  )
                : fmt::format ("  {} {}\n", location, entry.second)
              );
          }
        );
      std::ranges::sort (paths);

      if (json)
      {
        return fmt::format
          ( R"({{"wait_id":"{}","correlation_id":{},"elapsed_ms":{},)"
            R"("timeout_ms":{},"requested_count":{},"pending":[{}]}})"
          , wait.id().value()
          , label
          , wait.elapsed().count()
          , timeout ? fmt::format ("{}", timeout->count()) : "null"
          , wait.requested_count()
          , fmt::join (paths, ",")
          );
      }

      return fmt::format
        ( "{}: correlation {}, elapsed {} ms, timeout {}, pending {}/{}\n{}"
        , wait.id().value()
        , label
        , wait.elapsed().count()
        , timeout ? fmt::format ("{} ms", timeout->count()) : "unlimited"
        , wait.pending().size()
        , wait.requested_count()
        , fmt::join (paths, "")
        );
    }

    [[nodiscard]] auto start_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control wait start OPTIONS

Wait for artifacts and import persistent remote artifacts locally.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} 'PATH SPAN'
                                  Absolute path below the local mount.
                                  Required and repeatable. Split at the
                                  last whitespace. Paths may have spaces.
  --{2} COUNT    Timeout in milliseconds, zero or more.
                                  Default: no deadline.
  --{4} ID             Workflow label, 1 to 256 UTF-8 bytes.
                                  Default: 'default'.
  --{3} FORMAT                 Output format. Default: 'human'.

Values:
  SPAN                            'temporary' or 'persistent'
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control wait start \
    --{0} /run/mcs/control \
    --{1} '/mnt/mcs/input.dat persistent' \
    --{2} 10000 \
    --{4} workflow-42 \
    --{3} json
)"
          , option::control_path
          , option::path_persistence
          , option::timeout_milliseconds
          , option::output
          , option::correlation_id
          )
        };

      return text;
    }

    [[nodiscard]] auto start (View args) -> int
    {
      auto const options
        { parse_options
          ( args
          , control::schema()
          . add (option::path_persistence)
          . add (option::timeout_milliseconds)
          . add (option::correlation_id)
          )
        };

      auto const correlation {options.correlation_id()};
      auto connection {Connection {options}};

      auto const results
        { connection.client().wait().start
          ( options.artifacts()
          , correlation
          , options.timeout()
          ).get()
        };

      return print_results (results, options);
    }

    [[nodiscard]] auto list_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control wait list OPTIONS

List live waits, their wait IDs and correlation labels, and pending paths.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} FORMAT                 Output format. Default: 'human'.

Values:
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control wait list \
    --{0} /run/mcs/control \
    --{1} json
)"
          , option::control_path
          , option::output
          )
        };

      return text;
    }

    [[nodiscard]] auto list (View args) -> int
    {
      auto const options {parse_options (args)};
      auto connection {Connection {options}};
      auto const waits {connection.client().wait().list()};
      auto const json
        { options.output().visit
          ( [] (auto const& output) noexcept
            {
              return std::is_same_v
                <std::decay_t<decltype (output)>, control::output::Json>;
            }
          )
        };
      auto entries {std::vector<std::string>{}};
      entries.reserve (waits.size());

      std::ranges::for_each
        ( waits
        , [&] (tiered_storage::service::wait::Status const& wait)
          {
            entries.emplace_back (describe (wait, json));
          }
        );
      std::ranges::sort (entries);

      if (json)
      {
        fmt::print ("[{}]\n", fmt::join (entries, ","));
      }
      else if (entries.empty())
      {
        fmt::print ("No pending waits.\n");
      }
      else
      {
        fmt::print ("{}", fmt::join (entries, ""));
      }

      return EXIT_SUCCESS;
    }

    [[nodiscard]] auto cancel_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control wait cancel OPTIONS

Cancel one wait without stopping its admitted transfers or other waits.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} ID                    Wait ID from 'wait list'. Required once.
  --{2} FORMAT                 Output format. Default: 'human'.

Values:
  FORMAT                          'human' or 'json'

Example:
  Set WAIT_ID to the wait ID reported by 'wait list', then run:
  mcs_tiered_storage_control wait cancel \
    --{0} /run/mcs/control \
    --{1} "$WAIT_ID" \
    --{2} json
)"
          , option::control_path
          , option::wait_id
          , option::output
          )
        };

      return text;
    }

    [[nodiscard]] auto cancel (View args) -> int
    {
      using tiered_storage::service::wait::AlreadyRequested;
      using tiered_storage::service::wait::NotPending;
      using tiered_storage::service::wait::Requested;

      auto const options
        { parse_options
          ( args
          , control::schema()
          . add (option::wait_id)
          )
        };
      auto const id {options.wait_id()};
      auto connection {Connection {options}};
      auto const result {connection.client().wait().cancel (id)};

      auto const outcome
        { std::visit
          ( mcs::util::overloaded
          { [] (Requested) noexcept -> std::string_view
            {
              return "requested";
            }
          , [] (AlreadyRequested) noexcept -> std::string_view
            {
              return "already_requested";
            }
          , [] (NotPending) noexcept -> std::string_view
            {
              return "not_pending";
            }
          }
          , result
          )
        };

      options.output().visit
        ( mcs::util::overloaded
          { [&] (control::output::Human)
            {
              fmt::print ("Wait {}: {}\n", id.value(), outcome);
            }
          , [&] (control::output::Json)
            {
              fmt::print
                ( R"({{"wait_id":"{}","outcome":"{}"}})" "\n"
                , id.value(), outcome
                );
            }
          }
        );

      return outcome == "not_pending" ? EXIT_FAILURE : EXIT_SUCCESS;
    }
  }

  namespace service
  {
    [[nodiscard]] auto finalize_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control service finalize OPTIONS

Stop accepting new production, drain admitted transfers, and check
that persistent artifacts not forgotten were backed. This does not
recheck backing files or guarantee crash durability.
The daemon remains running. After success, stop it separately:
  Directory provider: send SIGTERM to the PID in the control directory.
  FUSE provider: unmount with fusermount3 -u MOUNTPOINT.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} FORMAT                 Output format. Default: 'human'.

Values:
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control service finalize \
    --{0} /run/mcs/control \
    --{1} json
)"
          , option::control_path
          , option::output
          )
        };

      return text;
    }

    [[nodiscard]] auto finalize (View args) -> int
    {
      auto const options {parse_options (args)};

      auto connection {Connection {options}};

      connection.client().service().finalize();

      fmt::print ("{}\n", control::FMT::Success {options});

      return EXIT_SUCCESS;
    }

    [[nodiscard]] auto abort_help() -> std::string_view
    {
      static auto const text
        { fmt::format
          ( R"(Usage:
  mcs_tiered_storage_control service abort OPTIONS

Discard queued exports and imports and reject new produced announcements.
Wait for already-running transfers to finish. They are not cancelled.
No persistence guarantee is made for unexported artifacts.
The daemon remains running. After success, stop it separately:
  Directory provider: send SIGTERM to the PID in the control directory.
  FUSE provider: unmount with fusermount3 -u MOUNTPOINT.

Options:
  --{0} DIRECTORY        Control directory. Required once.
  --{1} FORMAT                 Output format. Default: 'human'.

Values:
  FORMAT                          'human' or 'json'

Example:
  mcs_tiered_storage_control service abort \
    --{0} /run/mcs/control \
    --{1} json
)"
          , option::control_path
          , option::output
          )
        };

      return text;
    }

    [[nodiscard]] auto abort (View args) -> int
    {
      auto const options {parse_options (args)};

      auto connection {Connection {options}};

      connection.client().service().abort();

      fmt::print ("{}\n", control::FMT::Success {options});

      return EXIT_SUCCESS;
    }
  }

  struct Command
  {
    std::string_view group;
    std::string_view verb;
    auto (*help_text)() -> std::string_view;
    auto (*run) (mcs::util::arguments::View) -> int;
  };

  constexpr auto control_commands
    { std::array
      { Command
        { .group = "artifact"
        , .verb = "produced"
        , .help_text = artifact::produced_help
        , .run = artifact::produced
        }
      , Command
        { .group = "artifact"
        , .verb = "evict"
        , .help_text = artifact::evict_help
        , .run = artifact::evict
        }
      , Command
        { .group = "artifact"
        , .verb = "forget"
        , .help_text = artifact::forget_help
        , .run = artifact::forget
        }
      , Command
        { .group = "artifact"
        , .verb = "status"
        , .help_text = artifact::status_help
        , .run = artifact::status
        }
      , Command
        { .group = "artifact"
        , .verb = "list"
        , .help_text = artifact::list_help
        , .run = artifact::list
        }
      , Command
        { .group = "wait"
        , .verb = "start"
        , .help_text = wait::start_help
        , .run = wait::start
        }
      , Command
        { .group = "wait"
        , .verb = "list"
        , .help_text = wait::list_help
        , .run = wait::list
        }
      , Command
        { .group = "wait"
        , .verb = "cancel"
        , .help_text = wait::cancel_help
        , .run = wait::cancel
        }
      , Command
        { .group = "service"
        , .verb = "finalize"
        , .help_text = service::finalize_help
        , .run = service::finalize
        }
      , Command
        { .group = "service"
        , .verb = "abort"
        , .help_text = service::abort_help
        , .run = service::abort
        }
      }
    };

  [[nodiscard]] auto find_command
    ( mcs::util::arguments::View args
    ) -> Command const*
  {
    if (args.size() < 3UL)
    {
      return nullptr;
    }

    auto const group {std::string_view {*std::next (std::begin (args))}};
    auto const verb {std::string_view {*std::next (std::begin (args), 2)}};

    auto const command
      { std::ranges::find_if
        ( control_commands
        , [&] (Command const& candidate) noexcept
          {
            return candidate.group == group && candidate.verb == verb;
          }
        )
      };

    return command == control_commands.end() ? nullptr : command;
  }

  auto help (mcs::util::arguments::View args) -> void
  {
    if (auto const command {find_command (args)})
    {
      fmt::print ("{}", command->help_text());

      return;
    }

    fmt::print
      ( "Usage:\n"
        "  mcs_tiered_storage_control GROUP COMMAND [OPTIONS]\n\n"
        "Commands:\n"
      );

    std::ranges::for_each
      ( control_commands
      , [] (Command const& command)
        {
          fmt::print ("  {} {}\n", command.group, command.verb);
        }
      );

    fmt::print ("\nUse GROUP COMMAND --help for command options.\n");
  }

  [[nodiscard]] auto run (mcs::util::arguments::View args) -> int
  {
    if (auto const command {find_command (args)})
    {
      return command->run (args.from (3UL));
    }

    throw std::invalid_argument
      { "unknown or missing command; use "
        "mcs_tiered_storage_control --help"
      };
  }
}

auto main (int argc, char const** argv) noexcept -> int
{
  return mcs::util::main (argc, argv, help, run);
}
