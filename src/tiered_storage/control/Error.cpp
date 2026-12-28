// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/control/Error.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::control
{
  Error::Error (std::string message)
    : tiered_storage::Error {std::move (message)}
  {}
}
