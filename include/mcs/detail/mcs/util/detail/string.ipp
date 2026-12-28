// Copyright (C) 2022-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <utility>

namespace mcs::util
{
  template<typename... Args>
    constexpr string::string (Args&&... args)
      noexcept (std::is_nothrow_constructible_v<std::string, Args&&...>)
        : _str {std::forward<Args> (args)...}
  {}
}

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter<mcs::util::string>::parse (ParseContext& context)
  {
    return context.begin();
  }
  template<typename FormatContext>
    constexpr auto formatter<mcs::util::string>::format
      ( mcs::util::string const& str
      , FormatContext& context
      ) const -> decltype (context.out())
  {
    fmt::format_to (context.out(), "\"");

    for (auto c : static_cast<std::string> (str))
    {
      if (c == '"')
      {
        fmt::format_to (context.out(), "{}", c);
      }

      fmt::format_to (context.out(), "{}", c);
    }

    return fmt::format_to (context.out(), "\"");
  }
}
