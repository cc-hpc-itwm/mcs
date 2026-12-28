// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/util/read/Read.hpp>
#include <mcs/util/read/Symbol.hpp>
#include <mcs/util/read/skip_whitespace.hpp>
#include <stdexcept>
#include <string>

namespace mcs::util::read
{
  template<typename Char>
    auto Read<string>::read
      ( State<Char>& state
      ) -> string
  {
    skip_whitespace (state);

    auto const quote {'"'};

    symbol (std::string (1, quote)) (state);

    auto taken {std::string{}};

    while (!state.end())
    {
      if (state.peek() != quote)
      {
        taken += state.head();
      }
      else
      {
        state.skip();

        if (state.end() || state.peek() != quote)
        {
          return string {taken};
        }
        else
        {
          taken += state.head();
        }
      }
    }

    throw std::runtime_error
      {fmt::format ("characters_with_{}_doubled", quote)};
  }
}
