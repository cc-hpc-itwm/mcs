// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/util/command_line/option/Parameter.hpp>

namespace mcs::fuse_storage::option
{
  using util::command_line::option::Parameter;
  using Presence = Parameter::Presence;

  constexpr auto content {Parameter {"content"}};
  constexpr auto fuse_embedding {"FUSE"};
  constexpr auto mountpoint {Parameter {"mountpoint"}};
  constexpr auto storage {Parameter {"storage", Presence::Optional{}}};
  constexpr auto storage_size_max
    { Parameter {"storage-size-max", Presence::Optional{}}
    };
  constexpr auto storage_size_used
    { Parameter {"storage-size-used", Presence::Optional{}}
    };
  constexpr auto storage_segment_create
    { Parameter {"storage-segment-create", Presence::Optional{}}
    };
  constexpr auto storage_segment_remove
    { Parameter {"storage-segment-remove", Presence::Optional{}}
    };
  constexpr auto storage_chunk_description
    { Parameter {"storage-chunk-description", Presence::Optional{}}
    };
}
