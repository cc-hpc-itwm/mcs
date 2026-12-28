// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include "assert_ok.hpp"
#include "read_file.hpp"
#include <fmt/format.h>
#include <mcs/share_service/shmem_client.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/main.hpp>
#include <stdexcept>
#include <string>
#include <tuple>

namespace
{
  [[nodiscard]] auto usage (mcs::util::arguments::View args) -> std::string
  {
    return fmt::format ("Usage: {} <socket> <description>", args.at (0));
  }

  auto help (mcs::util::arguments::View args) -> void
  {
    fmt::print ("{}\n", usage (args));
  }

  auto run (mcs::util::arguments::View args) -> int
  {
    if (args.size() != 3)
    {
      throw std::invalid_argument {usage (args)};
    }

    auto const description
      { mcs::test::shmem_compat::read_file<std::string> (args.at (2))
      };

    auto const chunk
      { mcs::test::shmem_compat::assert_ok
        ( "Invalid chunk"
        , mcs::share_service::shmem_client::Chunk
          { description.c_str()
          , description.size()
          }
        )
      };

    auto const client
      { mcs::test::shmem_compat::assert_ok
        ( "Cannot connect"
        , mcs::share_service::make_shmem_local_stream_client
          ( mcs::share_service::shmem_client::NumberOfThreads {1U}
          , args.at (1)
          )
        )
      };

    std::ignore = mcs::test::shmem_compat::assert_ok
      ( "Cannot remove segment"
      , client.remove (chunk)
      );

    return 0;
  }
}

auto main (int argc, char const** argv) noexcept -> int
{
  return mcs::util::main (argc, argv, help, run);
}
