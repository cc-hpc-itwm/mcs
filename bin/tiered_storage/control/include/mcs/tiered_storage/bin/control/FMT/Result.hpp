// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/tiered_storage/bin/control/Output.hpp>
#include <mcs/tiered_storage/service/Results.hpp>
#include <string>

namespace mcs::tiered_storage::bin::control
{
  struct Options;
}

namespace mcs::tiered_storage::bin::control::FMT
{
  struct Result
  {
    [[nodiscard]] Result (service::Results const&, Options const&);

  private:
    service::Results const& _results;
    Output _output;

    [[nodiscard]] static auto outcome_json
      ( service::Result const&
      ) -> std::string
      ;

    friend struct fmt::formatter<Result>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::bin::control::FMT::Result>
  {
    using Type = mcs::tiered_storage::bin::control::FMT::Result;

    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      auto format
        ( Type const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

#include "detail/Result.ipp"
