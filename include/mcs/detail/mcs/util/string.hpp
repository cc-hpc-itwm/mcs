// Copyright (C) 2022-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <compare>
#include <fmt/base.h>
#include <functional>
#include <string>
#include <type_traits>

namespace mcs::util
{
  // Wrapper around std::string with quoting in fmt.
  //
  struct string
  {
    template<typename... Args>
      constexpr explicit string (Args&&...)
        noexcept (std::is_nothrow_constructible_v<std::string, Args&&...>)
      ;

    operator std::string() const;

    auto operator<=> (string const&) const noexcept = default;

  private:
    std::string _str;

    friend struct std::hash<string>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::util::string>
  {
    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      constexpr auto format
        ( mcs::util::string const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

namespace std
{
  template<>
    struct hash<mcs::util::string>
  {
    auto operator() (mcs::util::string const&) const noexcept -> size_t;

  private:
    hash<decltype (mcs::util::string::_str)> _hash;
  };
}

#include "detail/string.ipp"
