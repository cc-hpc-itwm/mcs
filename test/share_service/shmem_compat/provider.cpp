// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <asio/local/stream_protocol.hpp>
#include <chrono>
#include <csignal>
#include <fmt/format.h>
#include <mcs/rpc/ScopedRunningIOContext.hpp>
#include <mcs/share_service/Provider.hpp>
#include <mcs/util/TemporaryDirectory.hpp>
#include <mcs/util/TemporaryFile.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/daemon.hpp>
#include <mcs/util/main.hpp>
#include <mcs/util/syscall/getpid.hpp>
#include <memory>
#include <stdexcept>
#include <string>

namespace
{
  [[nodiscard]] auto usage (mcs::util::arguments::View args) -> std::string
  {
    return fmt::format
      ( "Usage: {} <socket> <service-directory>", args.at (0)
      );
  }

  auto help (mcs::util::arguments::View args) -> void
  {
    fmt::print ("{}\n", usage (args));
  }

  auto provider_main
    ( mcs::util::arguments::View args
    , mcs::util::Daemon& daemon
    ) -> int
  {
    using Protocol = asio::local::stream_protocol;

    auto storages {mcs::share_service::Provider<Protocol>::Storages{}};

    auto io_context
      { mcs::rpc::ScopedRunningIOContext
        { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {1U}
        , SIGINT, SIGTERM
        }
      };

    auto provider
      { mcs::share_service::Provider<Protocol>
        { io_context
        , Protocol::endpoint {args.at (1)}
        , std::addressof (storages)
        }
      };

    auto directory {mcs::util::TemporaryDirectory {args.at (2)}};
    auto const pid_file
      { mcs::util::TemporaryFile
        { directory.path() / "PID"
        , "{}"
        , mcs::util::syscall::getpid()
        }
      };

    daemon.ready();

    io_context.join();

    return 0;
  }

  auto run (mcs::util::arguments::View args) -> int
  {
    if (args.size() != 3)
    {
      throw std::invalid_argument {usage (args)};
    }

    return mcs::util::daemonize
      ( args
      , mcs::util::daemon::Options
        { .startup_timeout = std::chrono::seconds {15}
        , .cleanup_timeout = std::chrono::seconds {5}
        }
      , provider_main
      );
  }
}

auto main (int argc, char const** argv) noexcept -> int
{
  return mcs::util::main (argc, argv, help, run);
}
