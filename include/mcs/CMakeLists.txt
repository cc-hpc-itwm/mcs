# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

mcs_install_sdk_headers (FILES Error.hpp)

add_subdirectory (core)
add_subdirectory (detail/mcs)
add_subdirectory (fuse_storage)

if (MCS_BLOCK_DEVICE)
  add_subdirectory (block_device)
endif()

if (MCS_SHARE_SERVICE)
  add_subdirectory (share_service)
endif()

if (MCS_TIERED_STORAGE)
  add_subdirectory (tiered_storage)
endif()
