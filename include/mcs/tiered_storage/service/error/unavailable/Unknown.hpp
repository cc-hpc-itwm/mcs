// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Unknown final : public error::Artifact<Unavailable>
  {
    ~Unknown() override = default;
    Unknown (Unknown const&) = default;
    Unknown (Unknown&&) noexcept = default;
    auto operator= (Unknown const&) -> Unknown& = default;
    auto operator= (Unknown&&) noexcept -> Unknown& = default;

  private:
    [[nodiscard]] explicit Unknown (artifact::Path);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Unknown>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::unavailable::Unknown
      >
  {
    using Type = tiered_storage::service::error::unavailable::Unknown;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
