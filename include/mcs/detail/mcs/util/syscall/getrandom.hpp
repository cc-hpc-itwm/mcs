// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <sys/types.h>

namespace mcs::util::syscall
{
  [[nodiscard]] auto getrandom (void*, std::size_t, unsigned int) -> ssize_t;
}
