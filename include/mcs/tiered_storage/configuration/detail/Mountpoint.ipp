// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/util/FMT/STD/FILESYSTEM/Path.hpp>

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter<mcs::tiered_storage::configuration::Mountpoint>::parse
      ( ParseContext& context
      )
  {
    return context.begin();
  }

  template<typename FormatContext>
    auto formatter<mcs::tiered_storage::configuration::Mountpoint>::format
      ( mcs::tiered_storage::configuration::Mountpoint const& mountpoint
      , FormatContext& context
      ) const -> decltype (context.out())
  {
    return fmt::format_to
      ( context.out()
      , "mcs::tiered_storage::configuration::Mountpoint {}"
      , mcs::util::FMT::STD::FILESYSTEM::Path {mountpoint.path()}
      );
  }
}
