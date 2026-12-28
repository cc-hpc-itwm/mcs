// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Persistence final : public error::Artifact<Unavailable>
  {
    [[nodiscard]] auto existing
      (
      ) const noexcept -> artifact::Persistence const&
      ;
    [[nodiscard]] auto requested
      (
      ) const noexcept -> artifact::Persistence const&
      ;

    ~Persistence() override = default;
    Persistence (Persistence const&) = default;
    Persistence (Persistence&&) noexcept = default;
    auto operator= (Persistence const&) -> Persistence& = default;
    auto operator= (Persistence&&) noexcept -> Persistence& = default;

  private:
    Persistence ( artifact::Path
                , artifact::Persistence
                , artifact::Persistence
                  );

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Persistence>;

    artifact::Persistence _existing;
    artifact::Persistence _requested;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::unavailable::Persistence
      >
  {
    using Type = tiered_storage::service::error::unavailable::Persistence;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
