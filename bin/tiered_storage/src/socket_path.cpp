// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/bin/socket_path.hpp>

namespace mcs::tiered_storage::bin
{
  auto socket_path
    ( std::filesystem::path const& control_path
    ) -> std::filesystem::path
  {
    return control_path / "socket";
  }
}
