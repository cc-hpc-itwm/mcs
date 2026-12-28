// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Cancelled final : public Unavailable
  {
    ~Cancelled() override = default;
    Cancelled (Cancelled const&) = default;
    Cancelled (Cancelled&&) noexcept = default;
    auto operator= (Cancelled const&) -> Cancelled& = default;
    auto operator= (Cancelled&&) noexcept -> Cancelled& = default;

  private:
    // Friend-only construction defined out of line.
    // NOLINTNEXTLINE (modernize-use-equals-delete)
    Cancelled();

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Cancelled>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::unavailable::Cancelled
      >
  {
    using Type = tiered_storage::service::error::unavailable::Cancelled;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
