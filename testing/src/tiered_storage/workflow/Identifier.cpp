// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/testing/tiered_storage/workflow/graph/Identifier.hpp>

namespace std
{
  auto hash< mcs::testing::tiered_storage::workflow::graph::Identifier
           >::operator()
      ( mcs::testing::tiered_storage::workflow::graph::Identifier const&
          identifier
      ) const noexcept -> size_t
  {
    return hash<size_t>{} (identifier._value);
  }
}
