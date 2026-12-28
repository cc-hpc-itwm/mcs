// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/failed/IO.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::failed::io
{
  struct Remove final : public error::failed::IO
  {
    [[nodiscard]] auto reason() const noexcept -> std::string const&;

    ~Remove() override = default;
    Remove (Remove const&) = default;
    Remove (Remove&&) noexcept = default;
    auto operator= (Remove const&) -> Remove& = default;
    auto operator= (Remove&&) noexcept -> Remove& = default;

  private:
    Remove (artifact::Path, std::filesystem::path, Diagnostic);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Remove>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::failed::io::Remove>
  {
    using Type = tiered_storage::service::error::failed::io::Remove;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
