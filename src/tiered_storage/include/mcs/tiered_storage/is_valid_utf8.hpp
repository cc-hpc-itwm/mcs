// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <string_view>

namespace mcs::tiered_storage::detail
{
  [[nodiscard]] auto is_valid_utf8 (std::string_view) noexcept -> bool;

  auto require_valid_utf8 (std::string_view) -> void;
}
