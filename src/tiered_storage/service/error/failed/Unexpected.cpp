// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/failed/Unexpected.hpp>
#include <service/error/FMT/Diagnostic.hpp>
#include <utility>

namespace mcs::tiered_storage::service::error::failed
{
  Unexpected::Unexpected (Diagnostic diagnostic)
    : Failed
      { fmt::format
        ( "unexpected failure: {}"
        , error::FMT::Diagnostic {diagnostic}
        )
      }
    , _diagnostic {std::move (diagnostic)}
  {}

  auto Unexpected::diagnostic() const noexcept -> Diagnostic const&
  {
    return _diagnostic;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::failed::Unexpected>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.diagnostic());
  }

  auto Implementation<tiered_storage::service::error::failed::Unexpected>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<tiered_storage::service::error::Diagnostic> (archive)};
  }
}
