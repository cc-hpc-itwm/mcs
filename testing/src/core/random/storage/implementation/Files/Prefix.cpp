// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <filesystem>
#include <mcs/testing/core/random/storage/implementation/Files/Prefix.hpp>

namespace mcs::testing::random
{
  auto value<core::storage::implementation::Files::Prefix>::operator()
    (
    ) -> core::storage::implementation::Files::Prefix
  {
    return core::storage::implementation::Files::Prefix
      {std::filesystem::path {_string()}};
  }
}
