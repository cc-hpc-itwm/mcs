// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <stdexcept>
#include <string>

// NOLINTNEXTLINE (modernize-concat-nested-namespaces), it is C++11
namespace mcs
{
  namespace test
  {
    namespace shmem_compat
    {
      template<typename Result>
        auto assert_ok (char const* error_prefix, Result result) -> Result
      {
        if (!result.ok())
        {
          throw std::runtime_error
            { std::string {error_prefix} + ": " + result.error()
            };
        }

        return result;
      }
    }
  }
}
