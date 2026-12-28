// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Native.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::diagnostic
{
  struct Code
  {
  public:
    [[nodiscard]] auto message() const noexcept -> std::string const&;
    [[nodiscard]] auto native() const noexcept -> Native const&;

  private:
    Code (std::string, Native);

    std::string _message;
    Native _native;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Code>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::diagnostic::Code>
  {
    using Type = tiered_storage::service::error::diagnostic::Code;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
