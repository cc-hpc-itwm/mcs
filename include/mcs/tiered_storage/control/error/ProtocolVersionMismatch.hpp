// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/control/Error.hpp>
#include <mcs/tiered_storage/control/protocol/Version.hpp>

namespace mcs::tiered_storage::control::error
{
  struct ProtocolVersionMismatch : public control::Error
  {
    ProtocolVersionMismatch
      ( protocol::Version expected
      , protocol::Version current
      );

    [[nodiscard]] auto expected() const noexcept -> protocol::Version;
    [[nodiscard]] auto current() const noexcept -> protocol::Version;

    ~ProtocolVersionMismatch() override = default;
    ProtocolVersionMismatch (ProtocolVersionMismatch const&) = default;
    ProtocolVersionMismatch (ProtocolVersionMismatch&&) noexcept = default;
    auto operator= (ProtocolVersionMismatch const&) -> ProtocolVersionMismatch& = default;
    auto operator= (ProtocolVersionMismatch&&) noexcept -> ProtocolVersionMismatch& = default;

  private:
    protocol::Version _expected;
    protocol::Version _current;
  };
}
