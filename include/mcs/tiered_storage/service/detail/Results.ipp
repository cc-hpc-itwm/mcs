// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <algorithm>
#include <functional>

namespace mcs::tiered_storage::service
{
  template<typename Function>
    requires (std::invocable< Function&
                            , artifact::Path const&
                            , Result const&
                            >
             )
    auto Results::for_each (Function function) const -> void
  {
    std::ranges::for_each
      ( _value
      , [&] (auto const& value)
          noexcept
          ( noexcept ( std::invoke (function, value.first, value.second)
                     )
          )
        {
          std::invoke (function, value.first, value.second);
        }
      );
  }
}
