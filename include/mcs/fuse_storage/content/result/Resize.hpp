// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/fuse_storage/content/result/resize/Error.hpp>
#include <mcs/fuse_storage/content/result/resize/Success.hpp>
#include <variant>

namespace mcs::fuse_storage::content::result
{
  using Resize = std::variant
    < resize::Success
    , resize::Error
    >;
}
