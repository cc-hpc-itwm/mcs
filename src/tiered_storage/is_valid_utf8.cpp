// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/is_valid_utf8.hpp>
#include <stdexcept>
#include <string_view>

namespace mcs::tiered_storage::detail
{
  auto is_valid_utf8 (std::string_view text) noexcept -> bool
  {
    while (!text.empty())
    {
      auto const first {static_cast<unsigned char> (text.front())};
      text.remove_prefix (1);
      if (first < 0x80)
      {
        continue;
      }

      if (first < 0xc2 || first > 0xf4)
      {
        return false;
      }

      auto const continuation {first < 0xe0 ? 1UL : first < 0xf0 ? 2UL : 3UL};
      if (text.size() < continuation)
      {
        return false;
      }

      auto lower {first == 0xe0 ? 0xa0U : first == 0xf0 ? 0x90U : 0x80U};
      auto upper {first == 0xed ? 0x9fU : first == 0xf4 ? 0x8fU : 0xbfU};
      auto remaining {continuation};
      while (remaining-- > 0)
      {
        auto const byte {static_cast<unsigned char> (text.front())};
        if (byte < lower || byte > upper)
        {
          return false;
        }
        text.remove_prefix (1);
        lower = 0x80U;
        upper = 0xbfU;
      }
    }

    return true;
  }

  auto require_valid_utf8 (std::string_view text) -> void
  {
    if (!is_valid_utf8 (text))
    {
      throw std::invalid_argument
        { "tiered-storage paths must contain valid UTF-8"
        };
    }
  }
}
