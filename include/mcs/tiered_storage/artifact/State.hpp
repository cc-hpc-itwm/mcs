// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/detail/StateFactory.fwd.hpp>
#include <mcs/tiered_storage/artifact/state/BackingOnly.hpp>
#include <mcs/tiered_storage/artifact/state/Copying.hpp>
#include <mcs/tiered_storage/artifact/state/ExportFailed.hpp>
#include <mcs/tiered_storage/artifact/state/LocalAndBacking.hpp>
#include <mcs/tiered_storage/artifact/state/LocalDirty.hpp>
#include <mcs/tiered_storage/artifact/state/LocalTemporary.hpp>
#include <mcs/tiered_storage/artifact/state/Released.hpp>
#include <mcs/util/is_visitor.hpp>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::artifact
{
  // Current local and backing availability state of an artifact.
  //
  struct State
  {
    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor
                 , state::LocalTemporary const&
                 , state::LocalDirty const&
                 , state::Copying const&
                 , state::LocalAndBacking const&
                 , state::Released const&
                 , state::ExportFailed const&
                 , state::BackingOnly const&
                 >
               )
      auto visit (Visitor&&) const;

  private:
    State (state::LocalTemporary) noexcept;
    State (state::LocalDirty) noexcept;
    State (state::Copying) noexcept;
    State (state::LocalAndBacking) noexcept;
    State (state::Released) noexcept;
    State (state::ExportFailed) noexcept;
    State (state::BackingOnly) noexcept;

    using Value = std::variant
      < state::LocalTemporary
      , state::LocalDirty
      , state::Copying
      , state::LocalAndBacking
      , state::Released
      , state::ExportFailed
      , state::BackingOnly
      >;

    Value _value;

    State (Value) noexcept;

    friend struct detail::StateFactory;
    friend struct fmt::formatter<State>;
    friend struct serialization::Implementation<State>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::artifact::State>
  {
    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      auto format
        ( mcs::tiered_storage::artifact::State const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::artifact::State>
  {
    using Type = tiered_storage::artifact::State;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

#include "detail/State.ipp"
