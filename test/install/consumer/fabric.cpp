// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <cstdlib>
#include <mcs/core/transport/implementation/libfabric/Client.hpp>
#include <rdma/fabric.h>
#include <stdexcept>

namespace
{
  [[nodiscard]] auto run() -> int
  {
    if (fi_version() < FI_VERSION (1, 11))
    {
      throw std::runtime_error {"installed libfabric dependency is too old"};
    }

    return EXIT_SUCCESS;
  }
}

auto main() -> int
{
  return run();
}
