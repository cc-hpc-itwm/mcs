// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/failed/IO.hpp>

namespace mcs::tiered_storage::service::error::failed::io
{
  struct Read final : public error::failed::IO
  {
    ~Read() override = default;
    Read (Read const&) = default;
    Read (Read&&) noexcept = default;
    auto operator= (Read const&) -> Read& = default;
    auto operator= (Read&&) noexcept -> Read& = default;

  private:
    Read (artifact::Path, std::filesystem::path, Diagnostic);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Read>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::failed::io::Read>
  {
    using Type = tiered_storage::service::error::failed::io::Read;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
