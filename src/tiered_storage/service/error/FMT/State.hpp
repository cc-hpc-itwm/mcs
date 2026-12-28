// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/tiered_storage/artifact/State.hpp>

namespace mcs::tiered_storage::service::error::FMT
{
  struct State
  {
    artifact::State const& _state;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::service::error::FMT::State>
    {
      using Type = mcs::tiered_storage::service::error::FMT::State;

      template<typename ParseContext>
        constexpr auto parse (ParseContext&);

      template<typename FormatContext>
        auto format
          ( Type const& value
          , FormatContext& context
          ) const -> decltype (context.out());
    };
}

#include "detail/State.ipp"
