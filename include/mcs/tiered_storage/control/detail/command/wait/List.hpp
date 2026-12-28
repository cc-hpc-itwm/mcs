// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/STD/vector.hpp>
#include <mcs/tiered_storage/service/wait/Status.hpp>
#include <vector>

namespace mcs::tiered_storage::control::detail::command::wait
{
  struct List
  {
    using Response = std::vector<tiered_storage::service::wait::Status>;
  };
}
