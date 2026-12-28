// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/tiered_storage/control/error/ProtocolVersionMismatch.hpp>

namespace mcs::tiered_storage::control::error
{
  ProtocolVersionMismatch::ProtocolVersionMismatch
    ( protocol::Version expected
    , protocol::Version current
    )
      : control::Error
        { fmt::format
            ( "tiered storage protocol version mismatch: "
              "expected '{}', current '{}'"
            , expected
            , current
            )
        }
      , _expected {expected}
      , _current {current}
  {}

  auto ProtocolVersionMismatch::expected
    (
    ) const noexcept -> protocol::Version
  {
    return _expected;
  }

  auto ProtocolVersionMismatch::current
    (
    ) const noexcept -> protocol::Version
  {
    return _current;
  }
}
