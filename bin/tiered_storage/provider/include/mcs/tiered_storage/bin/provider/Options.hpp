// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/bin/option/ControlPath.hpp>
#include <mcs/util/command_line/option/Parameter.hpp>

namespace mcs::tiered_storage::bin::provider::option
{
  using Parameter = util::command_line::option::Parameter;
  using Presence = Parameter::Presence;

  using bin::option::control_path;
  constexpr auto backing {Parameter {"backing"}};
  constexpr auto backing_poll_milliseconds
    { Parameter {"mcs-backing-poll-milliseconds", Presence::Optional{}}
    };
  constexpr auto transfer_buffer_bytes
    { Parameter {"mcs-transfer-buffer-bytes", Presence::Optional{}}
    };
  constexpr auto export_worker_count
    { Parameter {"mcs-export-worker-count", Presence::Optional{}}
    };
  constexpr auto export_queue_capacity
    { Parameter {"mcs-export-queue-capacity", Presence::Optional{}}
    };
  constexpr auto import_worker_count
    { Parameter {"mcs-import-worker-count", Presence::Optional{}}
    };
  constexpr auto import_queue_capacity
    { Parameter {"mcs-import-queue-capacity", Presence::Optional{}}
    };
}
