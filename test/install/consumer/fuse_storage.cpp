// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <cstdlib>
#include <mcs/fuse/session/Options.hpp>
#include <mcs/fuse_storage/State.hpp>
#include <memory>
#include <stdexcept>

namespace
{
  [[nodiscard]] auto run() -> int
  {
    auto native {fuse_cmdline_opts {.foreground = 1}};
    auto options {mcs::fuse::session::Options {std::addressof (native)}};

    if (options.foreground() != 1 || fuse_version() < 318)
    {
      throw std::runtime_error {"installed FUSE configuration mismatch"};
    }

    return EXIT_SUCCESS;
  }
}

auto main() -> int
{
  return run();
}
