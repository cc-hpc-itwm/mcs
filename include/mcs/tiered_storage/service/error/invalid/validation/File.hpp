// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <optional>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  struct File
  {
  public:
    [[nodiscard]] auto mode
      (
      ) const noexcept -> std::optional<unsigned int> const&
      ;

  private:
    explicit File (std::optional<unsigned int>);

    std::optional<unsigned int> _mode;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<File>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::invalid::validation::File
      >
  {
    using Type = tiered_storage::service::error::invalid::validation::File;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
