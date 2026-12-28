# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_include_directories (mcs PRIVATE
  "${PROJECT_SOURCE_DIR}/src"
)
if (MCS_TIERED_STORAGE)
  target_include_directories (mcs PRIVATE
    "${PROJECT_SOURCE_DIR}/src/tiered_storage"
    "${PROJECT_SOURCE_DIR}/src/tiered_storage/include"
  )
endif()
target_link_libraries (mcs PUBLIC mcs_config)
set_target_properties (mcs PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources (mcs PRIVATE Error.cpp)

add_subdirectory (core)
add_subdirectory (fuse_storage)
add_subdirectory (detail/fuse)
add_subdirectory (detail/rpc)
add_subdirectory (detail/serialization)
add_subdirectory (detail/util)

if (MCS_BLOCK_DEVICE)
  add_subdirectory (block_device)
endif()

if (MCS_SHARE_SERVICE)
  add_subdirectory (share_service)
endif()

if (MCS_TIERED_STORAGE)
  add_subdirectory (tiered_storage)
endif()
