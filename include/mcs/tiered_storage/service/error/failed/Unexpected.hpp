// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Diagnostic.hpp>
#include <mcs/tiered_storage/service/error/Failed.hpp>

namespace mcs::tiered_storage::service::error::failed
{
  struct Unexpected final : public Failed
  {
    [[nodiscard]] auto diagnostic() const noexcept -> Diagnostic const&;

  private:
    explicit Unexpected (Diagnostic);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Unexpected>;

    Diagnostic _diagnostic;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::failed::Unexpected>
  {
    using Type = tiered_storage::service::error::failed::Unexpected;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
