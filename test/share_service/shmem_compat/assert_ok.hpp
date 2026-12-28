// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

// NOLINTNEXTLINE (modernize-concat-nested-namespaces), it is C++11
namespace mcs
{
  namespace test
  {
    namespace shmem_compat
    {
      template<typename Result>
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto assert_ok
          ( char const* error_prefix
          , Result
          ) -> Result;
    }
  }
}

#include "detail/assert_ok.ipp"
