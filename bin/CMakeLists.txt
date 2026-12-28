# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_subdirectory (core)
add_subdirectory (detail/rpc)
add_subdirectory (detail/util/ASIO/demo)

if (MCS_BLOCK_DEVICE)
  add_subdirectory (block_device)
endif()

if (MCS_SHARE_SERVICE)
  add_subdirectory (share_service)
endif()

if (MCS_TIERED_STORAGE)
  add_subdirectory (tiered_storage)
endif()

if (MCS_FUSE_STORAGE)
  add_subdirectory (fuse_storage)
endif()
