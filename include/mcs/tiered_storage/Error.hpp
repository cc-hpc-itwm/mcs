// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/Error.hpp>
#include <string>

namespace mcs::tiered_storage
{
  struct Error : mcs::Error
  {
  protected:
    explicit Error (std::string);
  };
}
