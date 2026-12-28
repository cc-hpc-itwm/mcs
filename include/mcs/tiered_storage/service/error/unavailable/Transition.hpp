// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>
#include <mcs/tiered_storage/service/result/Status.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Transition final : public error::Artifact<Unavailable>
  {
    [[nodiscard]] auto existing() const noexcept -> result::Status const&;
    [[nodiscard]] auto requested() const noexcept -> artifact::State const&;

    ~Transition() override = default;
    Transition (Transition const&) = default;
    Transition (Transition&&) noexcept = default;
    auto operator= (Transition const&) -> Transition& = default;
    auto operator= (Transition&&) noexcept -> Transition& = default;

  private:
    Transition (artifact::Path, result::Status, artifact::State);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Transition>;

    result::Status _existing;
    artifact::State _requested;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::unavailable::Transition
      >
  {
    using Type = tiered_storage::service::error::unavailable::Transition;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
