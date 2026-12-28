// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/fuse_storage/Content.hpp>
#include <mcs/fuse_storage/state/Access.hpp>
#include <mcs/util/not_null.hpp>

namespace mcs::fuse_storage::state::inode::kind
{
  template<is_content Content>
    struct File
  {
    mcs::util::not_null<typename Content::State> content_state;
    mcs::util::not_null<access::Write const> write_access;
  };
}
