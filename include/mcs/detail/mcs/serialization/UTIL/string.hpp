// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/STD/string.hpp>
#include <mcs/util/string.hpp>

namespace mcs::serialization
{
  template<>
    struct Implementation<util::string>
  {
    using Type = util::string;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}
