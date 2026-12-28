// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Failed.hpp>

namespace mcs::tiered_storage::service::error::failed
{
  struct Export final : public error::Artifact<Failed>
  {
    ~Export() override = default;
    Export (Export const&) = default;
    Export (Export&&) noexcept = default;
    auto operator= (Export const&) -> Export& = default;
    auto operator= (Export&&) noexcept -> Export& = default;

  private:
    [[nodiscard]] explicit Export (artifact::Path);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Export>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::failed::Export>
  {
    using Type = tiered_storage::service::error::failed::Export;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
