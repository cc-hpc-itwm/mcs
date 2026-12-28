// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/service/Results.hpp>

namespace mcs::tiered_storage::control::detail::command::artifact
{
  struct List
  {
    using Response = tiered_storage::service::Results;
  };
}
