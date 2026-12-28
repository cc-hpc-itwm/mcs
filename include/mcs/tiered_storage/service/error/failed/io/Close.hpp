// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/failed/IO.hpp>

namespace mcs::tiered_storage::service::error::failed::io
{
  struct Close final : public error::failed::IO
  {
    ~Close() override = default;
    Close (Close const&) = default;
    Close (Close&&) noexcept = default;
    auto operator= (Close const&) -> Close& = default;
    auto operator= (Close&&) noexcept -> Close& = default;

  private:
    Close (artifact::Path, std::filesystem::path, Diagnostic);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Close>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::failed::io::Close>
  {
    using Type = tiered_storage::service::error::failed::io::Close;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
