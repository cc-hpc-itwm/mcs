// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/service/Error.hpp>
#include <string>

namespace mcs::tiered_storage::service::error
{
  struct Unavailable : public service::Error
  {
  protected:
    explicit Unavailable (std::string);
  };
}
