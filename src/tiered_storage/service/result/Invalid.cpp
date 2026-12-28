// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/result/Invalid.hpp>
#include <service/result/detail/ErrorName.hpp>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  Invalid::Invalid (error::invalid::Validation value)
    : Invalid {Cause {std::move (value)}}
  {}

  Invalid::Invalid (error::invalid::Argument value)
    : Invalid {Cause {std::move (value)}}
  {}

  Invalid::Invalid (Cause value)
    : _cause {std::move (value)}
  {}

  auto Invalid::reason() const -> std::string
  {
    return std::visit
      ( [] (auto const& error) -> std::string
        {
          return error.what();
        }
        , _cause
      );
  }

  auto Invalid::type() const -> std::string_view
  {
    return std::visit (detail::ErrorName{}, _cause);
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::result::Invalid>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value._cause);
  }

  auto Implementation<tiered_storage::service::result::Invalid>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Cause> (archive)};
  }
}
