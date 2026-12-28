// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <iosfwd>
#include <mcs/core/storage/implementation/Files.hpp>

namespace mcs::core::storage::implementation
{
  auto PrintTo (Files::Prefix const&, std::ostream*) -> void;
}
