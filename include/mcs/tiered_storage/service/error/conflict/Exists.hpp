// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Conflict.hpp>

namespace mcs::tiered_storage::service::error::conflict
{
  struct Exists final : public error::Artifact<Conflict>
  {
    [[nodiscard]] auto location
      (
      ) const noexcept -> std::filesystem::path const&
      ;

  private:
    Exists (artifact::Path, std::filesystem::path);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Exists>;

    std::filesystem::path _location;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::conflict::Exists>
  {
    using Type = tiered_storage::service::error::conflict::Exists;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
