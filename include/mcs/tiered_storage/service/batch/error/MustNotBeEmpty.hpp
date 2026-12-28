// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/service/detail/BatchValidationAccess.fwd.hpp>
#include <mcs/tiered_storage/service/error/Invalid.hpp>

namespace mcs::tiered_storage::service::batch::error
{
  struct MustNotBeEmpty : public service::error::Invalid
  {
    ~MustNotBeEmpty() override = default;
    MustNotBeEmpty (MustNotBeEmpty const&) = default;
    MustNotBeEmpty (MustNotBeEmpty&&) noexcept = default;
    auto operator= (MustNotBeEmpty const&) -> MustNotBeEmpty& = default;
    auto operator= (MustNotBeEmpty&&) noexcept -> MustNotBeEmpty& = default;

  private:
    // Friend-only construction defined out of line.
    // NOLINTNEXTLINE (modernize-use-equals-delete)
    MustNotBeEmpty();

    friend struct service::detail::BatchValidationAccess;
  };
}
