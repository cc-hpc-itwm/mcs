// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <tuple>
#include <variant>

namespace mcs::tiered_storage::error
{
  template<is_directory... Directories>
    requires (sizeof... (Directories) >= 2)
    Overlapping::Overlapping (Directories const&... directories)
      : tiered_storage::Error
        { fmt::format
          ( "Directories must be pairwise disjoint: {}."
          , fmt::join (std::tie (directories...), ", ")
          )
        }
      , _directories {Directory {directories}...}
  {}

  template<typename Visitor>
    requires ( util::is_visitor
               < Visitor&
               , configuration::Mountpoint const&
               , configuration::Backing const&
               , control::Path const&
               >
             )
    auto Overlapping::for_each_directory (Visitor visitor) const -> void
  {
    std::ranges::for_each
      ( _directories
      , [&visitor] (Directory const& directory)
        {
          std::visit<void> (visitor, directory);
        }
      );
  }
}
