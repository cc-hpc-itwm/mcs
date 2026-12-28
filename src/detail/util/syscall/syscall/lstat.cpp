// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <exception>
#include <fmt/format.h>
#include <mcs/util/syscall/Error.hpp>
#include <mcs/util/syscall/lstat.hpp>
#include <system_error>

namespace mcs::util::syscall
{
  auto lstat (char const* path) -> struct stat
  try
  {
    struct stat status {};
    negative_one_throws_with_errno<void> (::lstat (path, &status));
    return status;
  }
  catch (std::system_error const&)
  {
    std::throw_with_nested
      (Error {fmt::format ("syscall::lstat (path = '{}')", path)});
  }
}
