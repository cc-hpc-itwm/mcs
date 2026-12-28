// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <utility>

namespace mcs::tiered_storage::service::detail
{
  struct ErrorFactory
  {
    template<typename Error, typename... Arguments>
      [[nodiscard]] static auto make (Arguments&&... arguments) -> Error
    {
      return Error {std::forward<Arguments> (arguments)...};
    }
  };
}
