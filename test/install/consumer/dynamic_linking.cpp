// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include "library.hpp"
#include <cstdlib>
#include <dlfcn.h>

auto main() -> int
{
  auto* const handle {dlopen (MCS_TEST_LIBRARY, RTLD_NOW)};

  if (handle == nullptr)
  {
    return EXIT_FAILURE;
  }

  auto const set
    { reinterpret_cast<decltype (&dltest_set)> (dlsym (handle, "dltest_set"))
    };
  auto const get
    { reinterpret_cast<decltype (&dltest_get)> (dlsym (handle, "dltest_get"))
    };

  auto const success
    {  set != nullptr
    && get != nullptr
    && set (42) == 42
    && get() == 42
    };

  auto const closed {dlclose (handle) == 0};

  return success && closed ? EXIT_SUCCESS : EXIT_FAILURE;
}
