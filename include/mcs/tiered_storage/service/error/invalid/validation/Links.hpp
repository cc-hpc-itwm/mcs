// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  struct Links
  {
  public:
    [[nodiscard]] auto count() const noexcept -> unsigned long;

  private:
    explicit Links (unsigned long);

    unsigned long _count;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Links>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::invalid::validation::Links
      >
  {
    using Type = tiered_storage::service::error::invalid::validation::Links;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
