// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <cerrno>
#include <exception>
#include <fmt/format.h>
#include <mcs/testing/syscall/execvp.hpp>
#include <mcs/util/syscall/Error.hpp>
#include <tuple>
#include <unistd.h>

namespace mcs::testing::syscall
{
  [[noreturn]] auto execvp (char const* file, char* const* arguments) -> void
  try
  {
    std::ignore = ::execvp (file, arguments);
    throw util::syscall::syscall_error (errno);
  }
  catch (...)
  {
    std::throw_with_nested
      ( util::syscall::Error
        {fmt::format ("syscall::execvp (file = '{}')", file)}
      );
  }
}
