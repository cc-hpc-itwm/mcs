// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/Links.hpp>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  Links::Links (unsigned long link_count)
    : _count {link_count}
  {}

  auto Links::count() const noexcept -> unsigned long
  {
    return _count;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::invalid::validation::Links>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.count());
  }

  auto Implementation<tiered_storage::service::error::invalid::validation::Links>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<unsigned long> (archive)};
  }
}
