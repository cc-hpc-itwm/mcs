// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/invalid/Argument.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service::error::invalid
{
  Argument::Argument (artifact::Path path, std::string reason)
      : Invalid
        { fmt::format
          ( "invalid artifact location '{}': {}"
          , path.path().string()
          , reason
          )
        }
      , _path {std::move (path)}
      , _reason {std::move (reason)}
  {}

  auto Argument::path() const noexcept -> artifact::Path const&
  {
    return _path;
  }

  auto Argument::reason() const noexcept -> std::string const&
  {
    return _reason;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::invalid::Argument>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());

    return save (archive, value.reason());
  }

  auto Implementation<tiered_storage::service::error::invalid::Argument>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type
      { load<tiered_storage::artifact::Path> (archive)
      , load<std::string> (archive)
      };
  }
}
