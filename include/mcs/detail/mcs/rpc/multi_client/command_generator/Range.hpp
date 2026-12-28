// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <iterator>
#include <type_traits>

namespace mcs::rpc::multi_client::command_generator
{
  // Produces the elements from the given (forward iterator) range
  // [*begin, *++begin, ...)
  //
  template<typename R>
    struct Range
  {
    constexpr Range (R range)
      noexcept (  std::is_nothrow_move_constructible_v<R>
               && noexcept (std::cbegin (range))
               );

    // Calling operator() more often then std::distance (std::cbegin
    // (range), std::cend (range)) yields undefined behavior
    //
    template<typename Client>
      constexpr auto operator() (Client const&);

  private:
    R _range;
    decltype (std::cbegin (_range)) _value {std::cbegin (_range)};
  };

  template<typename R>
    constexpr auto make_range (R range)
      noexcept (  std::is_nothrow_move_constructible_v<R>
               && noexcept (std::cbegin (range))
               );
}

#include "detail/Range.ipp"
