// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>
#include <mcs/tiered_storage/service/result/Status.hpp>

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Backing final : public error::Artifact<Unavailable>
  {
    [[nodiscard]] auto existing() const noexcept -> result::Status const&;

    ~Backing() override = default;
    Backing (Backing const&) = default;
    Backing (Backing&&) noexcept = default;
    auto operator= (Backing const&) -> Backing& = default;
    auto operator= (Backing&&) noexcept -> Backing& = default;

  private:
    Backing (artifact::Path, result::Status);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Backing>;

    result::Status _existing;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::unavailable::Backing
      >
  {
    using Type = tiered_storage::service::error::unavailable::Backing;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
