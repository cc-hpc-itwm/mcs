// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <functional>
#include <iterator>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/failed/Unbacked.hpp>
#include <service/error/FMT/Path.hpp>
#include <string>
#include <utility>
#include <vector>

namespace mcs::tiered_storage::service::error::failed
{
  Unbacked::Unbacked (std::vector<artifact::Path> paths)
    : Failed
      { std::invoke
        ( [&]
          {
            auto names {std::vector<std::string>{}};

            std::ranges::transform
              ( paths
              , std::back_inserter (names)
              , [] (artifact::Path const& path)
                {
                  return fmt::format ("{}", error::FMT::Path {path});
                }
              );

            return fmt::format
              ( "persistent artifacts are not backed: {}"
              , fmt::join (names, ", ")
              );
          }
        )
      }
    , _paths {std::move (paths)}
  {}

  auto Unbacked::paths() const noexcept -> std::vector<artifact::Path> const&
  {
    return _paths;
  }
}
