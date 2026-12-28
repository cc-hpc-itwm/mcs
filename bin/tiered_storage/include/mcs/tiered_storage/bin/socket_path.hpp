// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>

namespace mcs::tiered_storage::bin
{
  [[nodiscard]] auto socket_path
    ( std::filesystem::path const& control_path
    ) -> std::filesystem::path
    ;
}
