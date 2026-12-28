// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/configuration/Mountpoint.hpp>
#include <mcs/tiered_storage/is_valid_utf8.hpp>
#include <utility>

namespace mcs::tiered_storage::configuration
{
  Mountpoint::Mountpoint (util::AbsolutePath path)
    : _path {std::move (path)}
  {
    detail::require_valid_utf8 (_path.path().native());
  }

  auto Mountpoint::path() const -> std::filesystem::path
  {
    return _path.path();
  }
}
