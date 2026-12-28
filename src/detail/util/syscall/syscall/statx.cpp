// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <exception>
#include <fmt/format.h>
#include <mcs/util/syscall/Error.hpp>
#include <mcs/util/syscall/statx.hpp>
#include <sys/syscall.h>
#include <unistd.h>

namespace mcs::util::syscall
{
  auto statx
    ( int directory
    , char const* path
    , int flags
    , unsigned int mask
    ) -> struct statx
  try
  {
    struct statx status{};

    negative_one_throws_with_errno<void>
      ( ::syscall (SYS_statx, directory, path, flags, mask, &status)
      );

    return status;
  }
  catch (...)
  {
    std::throw_with_nested
      ( Error
        { fmt::format
          ( "syscall::statx (directory = {}, path = '{}', flags = {}, "
            "mask = {})"
          , directory
          , path
          , flags
          , mask
          )
        }
      );
  }
}
