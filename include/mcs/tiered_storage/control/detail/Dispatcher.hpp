// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/rpc/Dispatcher.hpp>
#include <mcs/tiered_storage/control/detail/Handler.hpp>
#include <mcs/tiered_storage/control/detail/command/Version.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Evict.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Forget.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/List.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Produced.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Status.hpp>
#include <mcs/tiered_storage/control/detail/command/service/Abort.hpp>
#include <mcs/tiered_storage/control/detail/command/service/Finalize.hpp>
#include <mcs/tiered_storage/control/detail/command/wait/Cancel.hpp>
#include <mcs/tiered_storage/control/detail/command/wait/List.hpp>
#include <mcs/tiered_storage/control/detail/command/wait/Start.hpp>

namespace mcs::tiered_storage::control::detail
{
  using Dispatcher = rpc::Dispatcher
                   < Handler
                   , command::Version
                   , command::artifact::Evict
                   , command::artifact::Forget
                   , command::artifact::List
                   , command::artifact::Produced
                   , command::artifact::Status
                   , command::service::Abort
                   , command::service::Finalize
                   , command::wait::Cancel
                   , command::wait::List
                   , command::wait::Start
                   >
    ;
}
