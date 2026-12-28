// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/result/Failed.hpp>
#include <service/result/detail/ErrorName.hpp>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  Failed::Failed (error::failed::io::Read value)
    : Failed {Cause {std::move (value)}}
  {}

  Failed::Failed (error::failed::io::Write value)
    : Failed {Cause {std::move (value)}}
  {}

  Failed::Failed (error::failed::io::Close value)
    : Failed {Cause {std::move (value)}}
  {}

  Failed::Failed (error::failed::io::Remove value)
    : Failed {Cause {std::move (value)}}
  {}

  Failed::Failed (error::failed::Export value)
    : Failed {Cause {std::move (value)}}
  {}

  Failed::Failed (error::failed::Unexpected value)
    : Failed {Cause {std::move (value)}}
  {}

  Failed::Failed (Cause value)
    : _cause {std::move (value)}
  {}

  auto Failed::reason() const -> std::string
  {
    return std::visit
      ( [] (auto const& error) -> std::string
        {
          return error.what();
        }
      , _cause
      );
  }

  auto Failed::type() const -> std::string_view
  {
    return std::visit (detail::ErrorName{}, _cause);
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::result::Failed>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value._cause);
  }

  auto Implementation<tiered_storage::service::result::Failed>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Cause> (archive)};
  }
}
