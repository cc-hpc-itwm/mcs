// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <string>

namespace mcs::tiered_storage::service::wait
{
  // An opaque workflow label: 1 to 256 bytes of valid UTF-8.
  // Multiple waits may carry the same label.
  //
  struct CorrelationID
  {
    [[nodiscard]] explicit CorrelationID (std::string);

    [[nodiscard]] auto value() const noexcept -> std::string const&;

  private:
    std::string _value;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::wait::CorrelationID>
  {
    using Type = tiered_storage::service::wait::CorrelationID;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
