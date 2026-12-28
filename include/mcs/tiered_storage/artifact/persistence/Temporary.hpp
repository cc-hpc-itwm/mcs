// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

namespace mcs::tiered_storage::artifact::persistence
{
  // Artifact data stays local and is not copied to backing storage.
  //
  struct Temporary{};
}
