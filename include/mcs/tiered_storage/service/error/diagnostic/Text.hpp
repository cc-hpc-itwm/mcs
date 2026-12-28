// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::diagnostic
{
  struct Text
  {
  public:
    [[nodiscard]] auto message() const noexcept -> std::string const&;

  private:
    explicit Text (std::string);

    std::string _message;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Text>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::diagnostic::Text>
  {
    using Type = tiered_storage::service::error::diagnostic::Text;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
