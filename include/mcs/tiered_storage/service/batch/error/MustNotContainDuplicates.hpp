// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/service/detail/BatchValidationAccess.fwd.hpp>
#include <mcs/tiered_storage/service/error/Invalid.hpp>

namespace mcs::tiered_storage::service::batch::error
{
  struct MustNotContainDuplicates : public service::error::Invalid
  {
    ~MustNotContainDuplicates() override = default;
    MustNotContainDuplicates (MustNotContainDuplicates const&) = default;
    MustNotContainDuplicates (MustNotContainDuplicates&&) noexcept = default;
    auto operator= (MustNotContainDuplicates const&) -> MustNotContainDuplicates& = default;
    auto operator= (MustNotContainDuplicates&&) noexcept -> MustNotContainDuplicates& = default;

  private:
    // Friend-only construction defined out of line.
    // NOLINTNEXTLINE (modernize-use-equals-delete)
    MustNotContainDuplicates();

    friend struct service::detail::BatchValidationAccess;
  };
}
