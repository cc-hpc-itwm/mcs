// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Code.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service::error::diagnostic
{
  Code::Code (std::string message, Native native)
    : _message {std::move (message)}, _native {std::move (native)}
  {}

  auto Code::message() const noexcept -> std::string const&
  {
    return _message;
  }

  auto Code::native() const noexcept -> Native const&
  {
    return _native;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::diagnostic::Code>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.message());

    return save (archive, value.native());
  }

  auto Implementation<tiered_storage::service::error::diagnostic::Code>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type
      { load<std::string> (archive)
      , load<tiered_storage::service::error::diagnostic::Native> (archive)
      };
  }
}
