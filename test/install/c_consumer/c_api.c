// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/core/storage/c_api.h>

struct mcs_core_storage mcs_core_storage_methods (void)
{
  return (struct mcs_core_storage) {.construct = 0};
}
