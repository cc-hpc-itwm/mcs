// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <asio/io_context.hpp>
#include <asio/local/stream_protocol.hpp>
#include <asio/signal_set.hpp>
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <fmt/format.h>
#include <mcs/rpc/ScopedRunningIOContext.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/bin/provider/Options.hpp>
#include <mcs/tiered_storage/bin/provider/make_configuration.hpp>
#include <mcs/tiered_storage/bin/socket_path.hpp>
#include <mcs/tiered_storage/control/Provider.hpp>
#include <mcs/util/FMT/STD/FILESYSTEM/Path.hpp>
#include <mcs/util/TemporaryDirectory.hpp>
#include <mcs/util/TemporaryFile.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/command_line/Parsed.hpp>
#include <mcs/util/command_line/Schema.hpp>
#include <mcs/util/daemon.hpp>
#include <mcs/util/daemon/option.hpp>
#include <mcs/util/syscall/getpid.hpp>
#include <memory>
#include <stdexcept>
#include <system_error>

namespace
{
  namespace option = mcs::tiered_storage::bin::provider::option;
  constexpr auto local_directory
    { mcs::util::command_line::option::Parameter {"local-directory"}
    };

  auto help (mcs::util::arguments::View) -> void
  {
    fmt::print
      ( R"(Usage:
  mcs_tiered_storage_provider_directory [{0}]
    --{1} LOCAL_DIRECTORY --{2} BACKING
    --{3} CONTROL_PATH [SERVICE_OPTIONS]

Run the tiered-storage service on existing directories.
The local, backing, and control directories must be disjoint.
Daemonizes by default. Returns once the control socket is ready.
Finalize before stopping to drain exports. SIGINT or SIGTERM stops the
provider and aborts remaining work.

Required options:
  --{1} LOCAL_DIRECTORY   Existing, empty local directory.
  --{2} BACKING                   Existing shared backing directory.
  --{3} CONTROL_PATH         New directory for socket and PID.

Optional flags:
  {0}             Run in the foreground.

Service options (positive decimal integers):
  --{4} N   Poll interval in ms (default: 250).
  --{5} N       Copy buffer bytes (default: 1048576).
  --{6} N         Export workers (default: 1).
  --{7} N       Queued exports (default: 64).
  --{8} N         Import workers (default: 1).
  --{9} N       Queued imports (default: 64).

Example:
  mcs_tiered_storage_provider_directory \
    --{1} /local/mcs \
    --{2} /shared/mcs \
    --{3} /run/mcs/control
)"
      , mcs::util::daemon::option::foreground
      , local_directory
      , option::backing
      , option::control_path
      , option::backing_poll_milliseconds
      , option::transfer_buffer_bytes
      , option::export_worker_count
      , option::export_queue_capacity
      , option::import_worker_count
      , option::import_queue_capacity
      );
  }

  auto validate_roots
    ( std::filesystem::path const& local
    , std::filesystem::path const& backing
    ) -> void
  {
    if (!std::filesystem::is_directory (local))
    {
      using mcs::util::FMT::STD::FILESYSTEM::Path;

      throw std::invalid_argument
        { fmt::format ("local directory is not a directory: {}", Path {local})
        };
    }
    if (!std::filesystem::is_empty (local))
    {
      using mcs::util::FMT::STD::FILESYSTEM::Path;

      throw std::invalid_argument
        { fmt::format ("local directory is not empty: {}", Path {local})
        };
    }

    if (!std::filesystem::is_directory (backing))
    {
      using mcs::util::FMT::STD::FILESYSTEM::Path;

      throw std::invalid_argument
        { fmt::format ("backing is not a directory: {}", Path {backing})
        };
    }
  }

  [[nodiscard]] auto run
    ( mcs::util::arguments::View arguments
    , mcs::util::Daemon& daemon
    ) -> int
  {
    auto const parsed
      { arguments.from (1UL).parse
        ( mcs::util::command_line::Schema{}
        . add (local_directory)
        . add (option::backing)
        . add (option::control_path)
        . add (option::backing_poll_milliseconds)
        . add (option::transfer_buffer_bytes)
        . add (option::export_worker_count)
        . add (option::export_queue_capacity)
        . add (option::import_worker_count)
        . add (option::import_queue_capacity)
        )
      };
    auto const local
      { std::filesystem::absolute (parsed.at (local_directory))
      };
    auto const backing
      { std::filesystem::absolute (parsed.at (option::backing))
      };
    auto const control_path
      { std::filesystem::absolute (parsed.at (option::control_path))
      };

    auto const configuration
      { mcs::tiered_storage::bin::provider::make_configuration
        ( mcs::tiered_storage::configuration::Mountpoint {local}
        , mcs::tiered_storage::configuration::Backing {backing}
        , control_path
        , parsed
        )
      };

    validate_roots (local, backing);

    std::filesystem::create_directories (control_path.parent_path());

    auto const control_directory
      { mcs::util::TemporaryDirectory {control_path}
      };
    std::filesystem::permissions
      ( control_directory.path()
      , std::filesystem::perms::owner_all
      , std::filesystem::perm_options::replace
      );

    auto service {mcs::tiered_storage::Service {configuration}};

    auto context
      { mcs::rpc::ScopedRunningIOContext
        { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {2U}
        }
      };

    auto provider
      { mcs::tiered_storage::control::Provider<asio::local::stream_protocol>
        { context
        , asio::local::stream_protocol::endpoint
          { mcs::tiered_storage::bin::socket_path (control_path)
          }
        , std::addressof (service)
        }
      };

    auto const pid_information
      { mcs::util::TemporaryFile
        { control_directory.path() / "PID"
        , "{}"
        , mcs::util::syscall::getpid()
        }
      };

    auto signal_context {asio::io_context{}};
    auto signals {asio::signal_set {signal_context, SIGINT, SIGTERM}};
    auto signal_error {asio::error_code{}};
    signals.async_wait
      ( [&signal_error] (asio::error_code error, int) noexcept
        {
          signal_error = error;
        }
      );

    daemon.ready();

    signal_context.run();

    if (signal_error)
    {
      throw std::system_error {signal_error};
    }

    service.abort();
    context.stop();
    context.join();

    return EXIT_SUCCESS;
  }
}

auto main (int argc, char const** argv) noexcept -> int
{
  return mcs::util::daemonize (argc, argv, help, run);
}
