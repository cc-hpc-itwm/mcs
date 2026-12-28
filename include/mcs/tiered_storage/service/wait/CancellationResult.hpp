// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/STD/variant.hpp>
#include <variant>

namespace mcs::tiered_storage::service::wait
{
  struct Requested{};
  struct AlreadyRequested{};
  struct NotPending{};

  using CancellationResult = std::variant
    < Requested
    , AlreadyRequested
    , NotPending
    >;
}
