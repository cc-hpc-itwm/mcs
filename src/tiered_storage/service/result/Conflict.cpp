// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/result/Conflict.hpp>
#include <service/result/detail/ErrorName.hpp>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  Conflict::Conflict (error::conflict::Artifact value)
    : Conflict {Cause {std::move (value)}}
  {}

  Conflict::Conflict (error::conflict::Exists value)
    : Conflict {Cause {std::move (value)}}
  {}

  Conflict::Conflict (Cause value)
    : _cause {std::move (value)}
  {}

  auto Conflict::reason() const -> std::string
  {
    return std::visit
      ( [] (auto const& error) -> std::string
        {
          return error.what();
        }
        , _cause
      );
  }

  auto Conflict::type() const -> std::string_view
  {
    return std::visit (detail::ErrorName{}, _cause);
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::result::Conflict>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value._cause);
  }

  auto Implementation<tiered_storage::service::result::Conflict>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Cause> (archive)};
  }
}
