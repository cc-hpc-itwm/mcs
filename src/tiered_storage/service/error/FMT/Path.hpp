// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/tiered_storage/artifact/Path.hpp>

namespace mcs::tiered_storage::service::error::FMT
{
  struct Path
  {
    artifact::Path const& _path;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::service::error::FMT::Path>
    {
      using Type = mcs::tiered_storage::service::error::FMT::Path;

      template<typename ParseContext>
        constexpr auto parse (ParseContext&);

      template<typename FormatContext>
        auto format
          ( Type const& value
          , FormatContext& context
          ) const -> decltype (context.out());
    };
}

#include "detail/Path.ipp"
