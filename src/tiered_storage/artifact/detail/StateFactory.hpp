// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/artifact/State.hpp>

namespace mcs::tiered_storage::artifact::detail
{
  struct StateFactory
  {
    [[nodiscard]] static auto make (state::LocalTemporary) noexcept -> State;
    [[nodiscard]] static auto make (state::LocalDirty) noexcept -> State;
    [[nodiscard]] static auto make (state::Copying) noexcept -> State;
    [[nodiscard]] static auto make (state::LocalAndBacking) noexcept -> State;
    [[nodiscard]] static auto make (state::Released) noexcept -> State;
    [[nodiscard]] static auto make (state::ExportFailed) noexcept -> State;
    [[nodiscard]] static auto make (state::BackingOnly) noexcept -> State;
  };
}
