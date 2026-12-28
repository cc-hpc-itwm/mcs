// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/core/memory/Size.hpp>
#include <mcs/testing/random/value.hpp>
#include <mcs/testing/random/value/integral.hpp>

namespace mcs::testing::random
{
  template<>
    struct value<core::memory::Size>
    : public value<core::memory::Size::underlying_type>
  {
    using Base = value<core::memory::Size::underlying_type>;
    using Base::Base;

    // Hide the integral generator so callers get a wrapped size.
    // NOLINTNEXTLINE (bugprone-derived-method-shadowing-base-method)
    auto operator()() -> core::memory::Size;
  };
}
