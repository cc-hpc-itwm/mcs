// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/util/read/Read.hpp>
#include <mcs/util/read/State.hpp>
#include <mcs/util/string.hpp>

namespace mcs::util::read
{
  template<>
    struct Read<string>
  {
    template<typename Char>
      static auto read
        ( State<Char>&
        ) -> string
        ;
  };
}

#include "detail/string.ipp"
