// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include "Handler.hpp"

namespace mcs::rpc::ping
{
  auto Handler::operator() (Ping ping) -> Ping::Response
  {
    return ping.data;
  }
}
