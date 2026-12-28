// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

namespace mcs::testing::syscall
{
  [[noreturn]] auto execvp (char const*, char* const*) -> void;
}
