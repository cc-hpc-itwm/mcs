// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/util/command_line/option/Parameter.hpp>

namespace mcs::tiered_storage::bin::option
{
  constexpr auto control_path
    { util::command_line::option::Parameter {"control-path"}
    };
}
