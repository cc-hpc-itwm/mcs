// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Conflict.hpp>
#include <mcs/tiered_storage/service/result/Status.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::conflict
{
  struct Artifact final : public error::Artifact<Conflict>
  {
    Artifact ( artifact::Path
             , result::Status existing
             , result::Status requested
             );

    [[nodiscard]] auto existing() const noexcept -> result::Status const&;
    [[nodiscard]] auto requested() const noexcept -> result::Status const&;

    ~Artifact() override = default;
    Artifact (Artifact const&) = default;
    Artifact (Artifact&&) noexcept = default;
    auto operator= (Artifact const&) -> Artifact& = default;
    auto operator= (Artifact&&) noexcept -> Artifact& = default;

  private:
    result::Status _existing;
    result::Status _requested;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::conflict::Artifact
      >
  {
    using Type = tiered_storage::service::error::conflict::Artifact;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
