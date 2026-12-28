// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Closed final : public Unavailable
  {
    ~Closed() override = default;
    Closed (Closed const&) = default;
    Closed (Closed&&) noexcept = default;
    auto operator= (Closed const&) -> Closed& = default;
    auto operator= (Closed&&) noexcept -> Closed& = default;

  private:
    // Friend-only construction defined out of line.
    // NOLINTNEXTLINE (modernize-use-equals-delete)
    Closed();

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Closed>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::unavailable::Closed
      >
  {
    using Type = tiered_storage::service::error::unavailable::Closed;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
