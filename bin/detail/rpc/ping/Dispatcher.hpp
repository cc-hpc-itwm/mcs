// Copyright (C) 2022-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include "Handler.hpp"
#include "Ping.hpp"
#include <mcs/rpc/Dispatcher.hpp>

namespace mcs::rpc::ping
{
  using Dispatcher = rpc::Dispatcher<Handler, Ping>;
}
