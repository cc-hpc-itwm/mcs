// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/failed/IO.hpp>

namespace mcs::tiered_storage::service::error::failed::io
{
  struct Write final : public error::failed::IO
  {
    ~Write() override = default;
    Write (Write const&) = default;
    Write (Write&&) noexcept = default;
    auto operator= (Write const&) -> Write& = default;
    auto operator= (Write&&) noexcept -> Write& = default;

  private:
    Write (artifact::Path, std::filesystem::path, Diagnostic);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Write>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::failed::io::Write>
  {
    using Type = tiered_storage::service::error::failed::io::Write;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
