// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/Error.hpp>
#include <string>

namespace mcs::tiered_storage::control
{
  struct Error : tiered_storage::Error
  {
  protected:
    explicit Error (std::string);
  };
}
