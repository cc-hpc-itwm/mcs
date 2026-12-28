// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::diagnostic
{
  struct Native
  {
  public:
    [[nodiscard]] auto category() const noexcept -> std::string const&;
    [[nodiscard]] auto value() const noexcept -> int;

  private:
    Native (std::string, int);

    std::string _category;
    int _value;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Native>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::diagnostic::Native
      >
  {
    using Type = tiered_storage::service::error::diagnostic::Native;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
