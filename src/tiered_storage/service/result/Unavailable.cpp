// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/result/Unavailable.hpp>
#include <service/result/detail/ErrorName.hpp>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  Unavailable::Unavailable (error::unavailable::Artifact value)
    : Unavailable {Cause {std::move (value)}}
  {}

  Unavailable::Unavailable (error::unavailable::Persistence value)
    : Unavailable {Cause {std::move (value)}}
  {}

  Unavailable::Unavailable (error::unavailable::Transition value)
    : Unavailable {Cause {std::move (value)}}
  {}

  Unavailable::Unavailable (error::unavailable::Backing value)
    : Unavailable {Cause {std::move (value)}}
  {}

  Unavailable::Unavailable (error::unavailable::Aborted value)
    : Unavailable {Cause {std::move (value)}}
  {}

  Unavailable::Unavailable (error::unavailable::Closed value)
    : Unavailable {Cause {std::move (value)}}
  {}

  Unavailable::Unavailable (error::unavailable::Cancelled value)
    : Unavailable {Cause {std::move (value)}}
  {}

  Unavailable::Unavailable (Cause value)
    : _cause {std::move (value)}
  {}

  auto Unavailable::reason() const -> std::string
  {
    return std::visit
      ( [] (auto const& error) -> std::string
        {
          return error.what();
        }
        , _cause
      );
  }

  auto Unavailable::type() const -> std::string_view
  {
    return std::visit (detail::ErrorName{}, _cause);
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::result::Unavailable>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value._cause);
  }

  auto Implementation<tiered_storage::service::result::Unavailable>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Cause> (archive)};
  }
}
