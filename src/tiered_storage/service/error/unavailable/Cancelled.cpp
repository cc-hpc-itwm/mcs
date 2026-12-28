// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/service/error/unavailable/Cancelled.hpp>

namespace mcs::tiered_storage::service::error::unavailable
{
  Cancelled::Cancelled()
    : Unavailable {"wait was cancelled"}
  {}
}

namespace mcs::serialization
{
  auto Implementation
    < tiered_storage::service::error::unavailable::Cancelled
    >::output (OArchive& archive, Type const&) -> OArchive&
  {
    return archive;
  }

  auto Implementation
    < tiered_storage::service::error::unavailable::Cancelled
    >::input (IArchive&) -> Type
  {
    return Type{};
  }
}
