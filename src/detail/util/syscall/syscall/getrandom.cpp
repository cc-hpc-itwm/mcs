// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/util/syscall/Error.hpp>
#include <mcs/util/syscall/getrandom.hpp>
#include <sys/random.h>

namespace mcs::util::syscall
{
  auto getrandom (void* bytes, std::size_t size, unsigned int flags)
    -> ssize_t
  {
    return negative_one_throws_with_errno<ssize_t>
      (::getrandom (bytes, size, flags));
  }
}
