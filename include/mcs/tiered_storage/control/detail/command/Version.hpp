// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/control/protocol/Version.hpp>

namespace mcs::tiered_storage::control::detail::command
{
  struct Version
  {
    using Response = mcs::tiered_storage::control::protocol::Version;
  };
}
