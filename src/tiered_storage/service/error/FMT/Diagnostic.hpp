// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/tiered_storage/service/error/Diagnostic.hpp>

namespace mcs::tiered_storage::service::error::FMT
{
  struct Diagnostic
  {
    mcs::tiered_storage::service::error::Diagnostic const& _diagnostic;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::service::error::FMT::Diagnostic>
  {
    using Type = mcs::tiered_storage::service::error::FMT::Diagnostic;

    template<typename ParseContext>
        constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      auto format
        ( Type const& value
        , FormatContext& context
          ) const -> decltype (context.out());
  };
}

#include "detail/Diagnostic.ipp"
