// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <artifact/detail/StateFactory.hpp>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/artifact/State.hpp>
#include <utility>

namespace mcs::tiered_storage::artifact
{
  State::State (Value value) noexcept
    : _value {std::move (value)}
  {}

  State::State (state::LocalTemporary value) noexcept
    : State {Value {value}}
  {}
  State::State (state::LocalDirty value) noexcept
    : State {Value {value}}
  {}
  State::State (state::Copying value) noexcept
    : State {Value {value}}
  {}
  State::State (state::LocalAndBacking value) noexcept
    : State {Value {value}}
  {}
  State::State (state::Released value) noexcept
    : State {Value {value}}
  {}
  State::State (state::ExportFailed value) noexcept
    : State {Value {std::move (value)}}
  {}
  State::State (state::BackingOnly value) noexcept
    : State {Value {value}}
  {}
}

namespace mcs::tiered_storage::artifact::detail
{
  auto StateFactory::make (state::LocalTemporary value) noexcept -> State
  {
    return State {value};
  }

  auto StateFactory::make (state::LocalDirty value) noexcept -> State
  {
    return State {value};
  }

  auto StateFactory::make (state::Copying value) noexcept -> State
  {
    return State {value};
  }

  auto StateFactory::make (state::LocalAndBacking value) noexcept -> State
  {
    return State {value};
  }

  auto StateFactory::make (state::Released value) noexcept -> State
  {
    return State {value};
  }

  auto StateFactory::make (state::ExportFailed value) noexcept -> State
  {
    return State {std::move (value)};
  }

  auto StateFactory::make (state::BackingOnly value) noexcept -> State
  {
    return State {value};
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::artifact::state::ExportFailed>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.error);

    return archive;
  }

  auto Implementation<tiered_storage::artifact::state::ExportFailed>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<std::string> (archive)};
  }

  auto Implementation<tiered_storage::artifact::State>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value._value);

    return archive;
  }

  auto Implementation<tiered_storage::artifact::State>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Value> (archive)};
  }
}
