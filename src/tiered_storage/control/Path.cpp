// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/control/Path.hpp>
#include <utility>

namespace mcs::tiered_storage::control
{
  Path::Path (util::AbsolutePath path)
    : _path {std::move (path)}
  {}

  auto Path::path() const -> std::filesystem::path const&
  {
    return _path.path();
  }
}
