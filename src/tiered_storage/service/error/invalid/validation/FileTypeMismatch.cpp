// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/FileTypeMismatch.hpp>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  FileTypeMismatch::FileTypeMismatch (Expected expected, unsigned int mode)
    : _expected {expected}
    , _mode {mode}
  {}

  auto FileTypeMismatch::expected() const noexcept -> Expected const&
  {
    return _expected;
  }

  auto FileTypeMismatch::mode() const noexcept -> unsigned int
  {
    return _mode;
  }
}

namespace mcs::serialization
{
  auto Implementation
    < tiered_storage::service::error::invalid::validation::FileTypeMismatch
    >::output
      ( OArchive& archive
      , Type const& value
      ) -> OArchive&
  {
    save (archive, value.expected());

    return save (archive, value.mode());
  }

  auto Implementation
    < tiered_storage::service::error::invalid::validation::FileTypeMismatch
    >::input (IArchive& archive) -> Type
  {
    return Type
      { load<Type::Expected> (archive)
      , load<unsigned int> (archive)
      };
  }
}
