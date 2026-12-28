// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <fmt/format.h>
#include <mcs/tiered_storage/bin/control/FMT/detail/escape_json.hpp>
#include <mcs/tiered_storage/is_valid_utf8.hpp>
#include <mcs/util/cast.hpp>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>

namespace mcs::tiered_storage::bin::control::FMT::detail
{
  auto escape_json (std::string_view input) -> std::string
  {
    if (!mcs::tiered_storage::detail::is_valid_utf8 (input))
    {
      throw std::invalid_argument
        { "JSON strings must contain valid UTF-8"
        };
    }

    auto result {std::string{}};

    std::ranges::for_each
      ( input
      , [&] (auto const character)
        {
          auto const code_unit {util::cast<int> (character)};

          switch (character)
          {
            case '"': result += R"(\")"; break;
            case '\\': result += R"(\\)"; break;
            case '\b': result += R"(\b)"; break;
            case '\f': result += R"(\f)"; break;
            case '\n': result += R"(\n)"; break;
            case '\r': result += R"(\r)"; break;
            case '\t': result += R"(\t)"; break;
            default:
              if (  code_unit >= 0
                 && util::cast<unsigned char> (code_unit) < 0x20U
                 )
              {
                result += fmt::format
                  ( "\\u{:04x}"
                  , util::cast<unsigned char> (code_unit)
                  );
              }
              else
              {
                result += character;
              }
          }
        }
      );

    return result;
  }
}
