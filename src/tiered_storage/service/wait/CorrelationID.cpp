// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/is_valid_utf8.hpp>
#include <mcs/tiered_storage/service/wait/CorrelationID.hpp>
#include <stdexcept>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service::wait
{
  CorrelationID::CorrelationID (std::string value)
    : _value {std::move (value)}
  {
    if (  _value.empty()
       || _value.size() > 256UL
       || !tiered_storage::detail::is_valid_utf8 (_value)
       )
    {
      throw std::invalid_argument
        { "correlation ID must contain 1 to 256 bytes of valid UTF-8"
        };
    }
  }

  auto CorrelationID::value() const noexcept -> std::string const&
  {
    return _value;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::wait::CorrelationID>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    return save (archive, value.value());
  }

  auto Implementation<tiered_storage::service::wait::CorrelationID>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<std::string> (archive)};
  }
}
