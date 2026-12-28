// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Invalid.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::invalid
{
  struct Argument final : public Invalid
  {
    [[nodiscard]] auto path() const noexcept -> artifact::Path const&;
    [[nodiscard]] auto reason() const noexcept -> std::string const&;

  private:
    Argument (artifact::Path, std::string);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Argument>;

    artifact::Path _path;
    std::string _reason;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::invalid::Argument>
  {
    using Type = tiered_storage::service::error::invalid::Argument;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
