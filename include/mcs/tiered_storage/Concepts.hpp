// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <concepts>
#include <mcs/tiered_storage/configuration/Backing.hpp>
#include <mcs/tiered_storage/configuration/Mountpoint.hpp>
#include <mcs/tiered_storage/control/Path.hpp>

namespace mcs::tiered_storage
{
  template<typename Directory>
    concept is_directory =
         std::same_as<Directory, configuration::Mountpoint>
      || std::same_as<Directory, configuration::Backing>
      || std::same_as<Directory, control::Path>
      ;
}
