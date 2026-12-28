// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/IArchive.hpp>
#include <mcs/serialization/OArchive.hpp>
#include <mcs/serialization/UTIL/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <string>
#include <utility>

namespace mcs::serialization
{
  auto Implementation<util::string>::output
    ( OArchive& oa
    , util::string const& value
    ) -> OArchive&
  {
    save (oa, static_cast<std::string> (value));

    return oa;
  }
  auto Implementation<util::string>::input
    ( IArchive& ia
    ) -> util::string
  {
    auto string {load<std::string> (ia)};

    return util::string {std::move (string)};
  }
}
