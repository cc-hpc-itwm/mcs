// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <exception>
#include <fmt/format.h>
#include <mcs/util/syscall/Error.hpp>
#include <mcs/util/syscall/fchmod.hpp>
#include <sys/stat.h>

namespace mcs::util::syscall
{
  auto fchmod (int descriptor, mode_t mode) -> void
  try
  {
    negative_one_throws_with_errno<void> (::fchmod (descriptor, mode));
  }
  catch (...)
  {
    std::throw_with_nested
      ( Error
        { fmt::format
          ( "syscall::fchmod (descriptor = {}, mode = {:04o})"
          , descriptor
          , mode
          )
        }
      );
  }
}
