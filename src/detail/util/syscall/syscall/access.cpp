// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <exception>
#include <fmt/format.h>
#include <mcs/util/syscall/Error.hpp>
#include <mcs/util/syscall/access.hpp>
#include <unistd.h>

namespace mcs::util::syscall
{
  auto access (char const* path, int mode) -> void
  try
  {
    negative_one_throws_with_errno<void> (::access (path, mode));
  }
  catch (std::system_error const&)
  {
    std::throw_with_nested
      (Error {fmt::format ("syscall::access ('{}', {})", path, mode)});
  }
}
