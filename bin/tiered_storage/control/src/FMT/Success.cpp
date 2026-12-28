// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/bin/control/FMT/Success.hpp>
#include <mcs/tiered_storage/bin/control/Options.hpp>

namespace mcs::tiered_storage::bin::control
{
  FMT::Success::Success (Options const& options)
    : _output {options.output()}
  {}
}
