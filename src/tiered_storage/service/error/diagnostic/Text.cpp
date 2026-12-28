// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Text.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service::error::diagnostic
{
  Text::Text (std::string message)
    : _message {std::move (message)}
  {}

  auto Text::message() const noexcept -> std::string const&
  {
    return _message;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::diagnostic::Text>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.message());
  }

  auto Implementation<tiered_storage::service::error::diagnostic::Text>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<std::string> (archive)};
  }
}
