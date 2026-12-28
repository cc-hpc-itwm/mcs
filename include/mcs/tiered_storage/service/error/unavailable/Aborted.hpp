// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Aborted final : public Unavailable
  {
    ~Aborted() override = default;
    Aborted (Aborted const&) = default;
    Aborted (Aborted&&) noexcept = default;
    auto operator= (Aborted const&) -> Aborted& = default;
    auto operator= (Aborted&&) noexcept -> Aborted& = default;

  private:
    // Friend-only construction defined out of line.
    // NOLINTNEXTLINE (modernize-use-equals-delete)
    Aborted();

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Aborted>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::unavailable::Aborted
      >
  {
    using Type = tiered_storage::service::error::unavailable::Aborted;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
