// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/util/execute_and_die_on_exception.hpp>

namespace mcs::testing::libraries
{
  auto execute (void (*callback)()) noexcept -> void;

  auto execute (void (*callback)()) noexcept -> void
  {
    util::execute_and_die_on_exception ("standalone consumer", callback);
  }
}
