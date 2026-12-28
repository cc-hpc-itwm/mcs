// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/Error.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage
{
  Error::Error (std::string message)
    : mcs::Error {std::move (message)}
  {}
}
