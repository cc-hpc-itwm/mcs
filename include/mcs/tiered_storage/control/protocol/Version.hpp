// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <compare>
#include <cstdint>
#include <fmt/base.h>
#include <mcs/serialization/Concepts.hpp>

namespace mcs::tiered_storage::control::protocol
{
  struct Version
  {
    [[nodiscard]] constexpr Version() noexcept = default;

    [[nodiscard]] constexpr auto operator<=>
      ( Version const&
      ) const noexcept = default
      ;

  private:
    [[nodiscard]] constexpr explicit Version (std::uint64_t) noexcept;

    std::uint64_t _value {2026122101U};

    friend struct fmt::formatter<Version>;
    friend struct serialization::Implementation<Version>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::control::protocol::Version>
  {
    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      constexpr auto format
        ( mcs::tiered_storage::control::protocol::Version const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<mcs::tiered_storage::control::protocol::Version>
  {
    using Type = mcs::tiered_storage::control::protocol::Version;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

#include "detail/Version.ipp"
