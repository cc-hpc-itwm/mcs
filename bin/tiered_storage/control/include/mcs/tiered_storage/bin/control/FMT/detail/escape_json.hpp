// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <string>
#include <string_view>

namespace mcs::tiered_storage::bin::control::FMT::detail
{
  [[nodiscard]] auto escape_json (std::string_view) -> std::string;
}
