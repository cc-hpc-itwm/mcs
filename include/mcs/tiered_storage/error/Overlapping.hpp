// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/Concepts.hpp>
#include <mcs/tiered_storage/Error.hpp>
#include <mcs/tiered_storage/configuration/Backing.hpp>
#include <mcs/tiered_storage/configuration/Mountpoint.hpp>
#include <mcs/tiered_storage/control/Path.hpp>
#include <mcs/util/is_visitor.hpp>
#include <variant>
#include <vector>

namespace mcs::tiered_storage::error
{
  struct Overlapping : tiered_storage::Error
  {
    template<is_directory... Directories>
      requires (sizeof... (Directories) >= 2)
      explicit Overlapping (Directories const&...);

    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor&
                 , configuration::Mountpoint const&
                 , configuration::Backing const&
                 , control::Path const&
                 >
               )
      auto for_each_directory (Visitor) const -> void;

  private:
    using Directory = std::variant
      < configuration::Mountpoint
      , configuration::Backing
      , control::Path
      >;

    std::vector<Directory> _directories;
  };
}

#include "detail/Overlapping.ipp"
