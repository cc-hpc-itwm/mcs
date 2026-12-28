// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>
#include <mcs/tiered_storage/service/result/Status.hpp>
#include <optional>
#include <string>

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Artifact final : public error::Artifact<Unavailable>
  {
    [[nodiscard]] auto existing
      (
      ) const noexcept -> std::optional<result::Status> const&
      ;

    ~Artifact() override = default;
    Artifact (Artifact const&) = default;
    Artifact (Artifact&&) noexcept = default;
    auto operator= (Artifact const&) -> Artifact& = default;
    auto operator= (Artifact&&) noexcept -> Artifact& = default;

  private:
    Artifact (artifact::Path, std::optional<result::Status>);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Artifact>;

    std::optional<result::Status> _existing;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::unavailable::Artifact
      >
  {
    using Type = tiered_storage::service::error::unavailable::Artifact;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
