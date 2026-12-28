// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/tiered_storage/bin/control/Output.hpp>

namespace mcs::tiered_storage::bin::control
{
  struct Options;
}

namespace mcs::tiered_storage::bin::control::FMT
{
  struct Success
  {
    [[nodiscard]] explicit Success (Options const&);

  private:
    Output _output;

    friend struct fmt::formatter<Success>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::bin::control::FMT::Success>
  {
    using Type = mcs::tiered_storage::bin::control::FMT::Success;

    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      auto format
        ( Type const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

#include "detail/Success.ipp"
