// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/Violation.hpp>
#include <tuple>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  Violation::Violation (Symlink value)
    : Violation {Value {std::move (value)}}
  {}

  Violation::Violation (File value)
    : Violation {Value {std::move (value)}}
  {}

  Violation::Violation (Links value)
    : Violation {Value {std::move (value)}}
  {}

  Violation::Violation (FileTypeMismatch value)
    : Violation {Value {std::move (value)}}
  {}

  Violation::Violation (Value value)
    : _violation {std::move (value)}
  {}
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::invalid::validation::Symlink>::output
    ( OArchive& archive
    , Type const&
    ) -> OArchive&
  {
    return archive;
  }

  auto Implementation<tiered_storage::service::error::invalid::validation::Symlink>::input
    ( IArchive& archive
    ) -> Type
  {
    std::ignore = archive;

    return Type{};
  }

  auto Implementation<tiered_storage::service::error::invalid::validation::Violation>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value._violation);
  }

  auto Implementation<tiered_storage::service::error::invalid::validation::Violation>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Value> (archive)};
  }
}
