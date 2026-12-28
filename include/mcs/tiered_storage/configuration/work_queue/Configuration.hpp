// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/configuration/work_queue/Capacity.hpp>
#include <mcs/tiered_storage/configuration/work_queue/NumberOfThreads.hpp>

namespace mcs::tiered_storage::configuration::work_queue
{
  struct Configuration
  {
    NumberOfThreads number_of_threads {1UL};
    Capacity capacity {64UL};
  };
}
