// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/service/batch/error/MustNotContainDuplicates.hpp>

namespace mcs::tiered_storage::service::batch::error
{
  MustNotContainDuplicates::MustNotContainDuplicates()
    : service::error::Invalid {"artifact batch contains duplicate paths"}
  {}
}
