// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/main.hpp>
#include <stdexcept>
#include <string>

extern "C" auto mcs_shmem_producer
  ( char const*
  , char const*
  , char const*
  , char const*
  ) -> int;

namespace
{
  [[nodiscard]] auto usage (mcs::util::arguments::View args) -> std::string
  {
    return fmt::format
      ( "Usage: {} <socket> <prefix> <payload> <description>"
      , args.at (0)
      );
  }

  auto help (mcs::util::arguments::View args) -> void
  {
    fmt::print ("{}\n", usage (args));
  }

  auto run (mcs::util::arguments::View args) -> int
  {
    if (args.size() != 5)
    {
      throw std::invalid_argument {usage (args)};
    }
    return mcs_shmem_producer
      ( args.at (1)
      , args.at (2)
      , args.at (3)
      , args.at (4)
      );
  }
}

auto main (int argc, char const** argv) noexcept -> int
{
  return mcs::util::main (argc, argv, help, run);
}
