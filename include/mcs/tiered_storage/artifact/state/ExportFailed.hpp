// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <string>

namespace mcs::tiered_storage::artifact::state
{
  // Artifact export failed.
  //
  struct ExportFailed
  {
    std::string error;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::artifact::state::ExportFailed>
  {
    using Type = tiered_storage::artifact::state::ExportFailed;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
