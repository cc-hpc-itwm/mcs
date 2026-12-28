// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <utility>

namespace mcs::rpc::multi_client::command_generator
{
  template<typename R>
    constexpr Range<R>::Range
      ( R range
      ) noexcept (  std::is_nothrow_move_constructible_v<R>
                 && noexcept (std::cbegin (range))
                 )

        : _range {std::move (range)}
  {}

  template<typename R>
    template<typename Client>
      constexpr auto Range<R>::operator()
        ( Client const&
        )
  {
    auto value {*_value};
    ++_value;
    return value;
  }

  template<typename R>
    constexpr auto make_range (R range)
      noexcept (  std::is_nothrow_move_constructible_v<R>
               && noexcept (std::cbegin (range))
               )
  {
    return Range<R> {std::move (range)};
  }
}
