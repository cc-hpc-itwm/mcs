// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <functional>
#include <utility>

namespace mcs::util::command_line
{
  template<typename Parse, typename T>
    requires (  std::invocable<Parse&&, std::string_view>
             && std::convertible_to
                < std::invoke_result_t<Parse&&, std::string_view>
                , T
                >
             )
    auto Parsed::value_or
      ( std::string_view name
      , Parse&& parse
      , T default_value
      ) const -> T
  {
    if (auto const value {optional (name)})
    {
      return std::invoke (std::forward<Parse> (parse), *value);
    }

    return default_value;
  }
}
