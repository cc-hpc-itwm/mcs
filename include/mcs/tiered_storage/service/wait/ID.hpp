// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <string>

namespace mcs::tiered_storage::service::wait
{
  // An opaque wait identifier scoped to a running service instance.
  //
  struct ID
  {
    [[nodiscard]] explicit ID (std::string);

    [[nodiscard]] auto value() const noexcept -> std::string const&;

  private:
    std::string _value;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::wait::ID>
  {
    using Type = tiered_storage::service::wait::ID;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
