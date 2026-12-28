// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/optional.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/File.hpp>
#include <optional>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  File::File (std::optional<unsigned int> file_mode)
    : _mode {file_mode}
  {}

  auto File::mode() const noexcept -> std::optional<unsigned int> const&
  {
    return _mode;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::invalid::validation::File>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.mode());
  }

  auto Implementation<tiered_storage::service::error::invalid::validation::File>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<std::optional<unsigned int>> (archive)};
  }
}
