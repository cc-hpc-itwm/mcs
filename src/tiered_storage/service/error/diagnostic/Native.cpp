// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Native.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service::error::diagnostic
{
  Native::Native (std::string category_name, int error_value)
    : _category {std::move (category_name)}, _value {error_value}
  {}

  auto Native::category() const noexcept -> std::string const&
  {
    return _category;
  }

  auto Native::value() const noexcept -> int
  {
    return _value;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::diagnostic::Native>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.category());

    return save (archive, value.value());
  }

  auto Implementation<tiered_storage::service::error::diagnostic::Native>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<std::string> (archive), load<int> (archive)};
  }
}
