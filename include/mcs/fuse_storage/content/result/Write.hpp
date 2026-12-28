// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/fuse_storage/content/result/write/Error.hpp>
#include <mcs/fuse_storage/content/result/write/Success.hpp>
#include <variant>

namespace mcs::fuse_storage::content::result
{
  using Write = std::variant
    < write::Success
    , write::Error
    >;
}
