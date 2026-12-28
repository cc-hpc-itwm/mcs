// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/wait/ID.hpp>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>

namespace mcs::tiered_storage::service::wait
{
  ID::ID (std::string value)
    : _value {std::move (value)}
  {
    auto const hexadecimal
      { [] (char character) noexcept
        {
          return (character >= '0' && character <= '9')
              || (character >= 'a' && character <= 'f')
              ;
        }
      };

    auto const text {std::string_view {_value}};

    if (  text.size() != 49UL
       || text[32] != ':'
       || !std::ranges::all_of (text.substr (0, 32), hexadecimal)
       || !std::ranges::all_of (text.substr (33), hexadecimal)
       )
    {
      throw std::invalid_argument {"invalid wait ID"};
    }
  }

  auto ID::value() const noexcept -> std::string const&
  {
    return _value;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::wait::ID>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.value());
  }

  auto Implementation<tiered_storage::service::wait::ID>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<std::string> (archive)};
  }
}
