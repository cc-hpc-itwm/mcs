// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/service/error/invalid/validation/FileTypeMismatch.hpp>
#include <string_view>

namespace mcs::tiered_storage::detail
{
  [[nodiscard]] auto expected_file_type_name
    ( service::error::invalid::validation::FileTypeMismatch::Expected const&
    ) -> std::string_view
    ;
}
