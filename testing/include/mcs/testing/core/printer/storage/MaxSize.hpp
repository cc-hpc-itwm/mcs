// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <iosfwd>
#include <mcs/core/storage/MaxSize.hpp>

namespace mcs::core::storage
{
  auto PrintTo (MaxSize const&, std::ostream*) -> void;
}
