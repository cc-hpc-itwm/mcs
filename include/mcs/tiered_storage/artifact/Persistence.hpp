// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/persistence/Persistent.hpp>
#include <mcs/tiered_storage/artifact/persistence/Temporary.hpp>
#include <mcs/util/is_visitor.hpp>
#include <mcs/util/read/Read.hpp>
#include <mcs/util/read/State.hpp>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::artifact
{
  // Policy specifying whether artifact data is retained in backing
  // storage.
  //
  struct Persistence
  {
    constexpr Persistence (persistence::Temporary) noexcept;
    constexpr Persistence (persistence::Persistent) noexcept;

    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor
                 , persistence::Temporary const&
                 , persistence::Persistent const&
                 >
               )
      constexpr auto visit (Visitor&&) const;

  private:
    using Value = std::variant
      < persistence::Temporary
      , persistence::Persistent
      >;

    Value _value;

    constexpr Persistence (Value) noexcept;

    friend struct fmt::formatter<Persistence>;
    friend struct serialization::Implementation<Persistence>;
    friend struct util::read::Read<Persistence>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::artifact::Persistence>
  {
    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      constexpr auto format
        ( mcs::tiered_storage::artifact::Persistence const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::artifact::Persistence>
  {
    using Type = tiered_storage::artifact::Persistence;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

namespace mcs::util::read
{
  template<>
    struct Read<tiered_storage::artifact::Persistence>
  {
    template<typename Char>
      static auto read
        ( State<Char>&
        ) -> tiered_storage::artifact::Persistence
      ;
  };
}

#include "detail/Persistence.ipp"
