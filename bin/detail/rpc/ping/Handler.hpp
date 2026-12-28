// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include "Ping.hpp"

namespace mcs::rpc::ping
{
  struct Handler
  {
    [[nodiscard]] auto operator() (Ping) -> Ping::Response;
  };
}
