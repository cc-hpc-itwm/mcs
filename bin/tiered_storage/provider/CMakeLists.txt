# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_library (mcs_tiered_storage_provider STATIC)
target_include_directories (mcs_tiered_storage_provider
  PUBLIC "${PROJECT_SOURCE_DIR}/bin/tiered_storage/provider/include"
  PRIVATE "${PROJECT_SOURCE_DIR}/src/tiered_storage/include"
)
target_link_libraries (mcs_tiered_storage_provider
  PRIVATE mcs
  PUBLIC mcs_tiered_storage_bin
)

add_subdirectory (src)

add_executable (mcs_tiered_storage_provider_directory Directory.cpp)
target_link_libraries (mcs_tiered_storage_provider_directory
  PRIVATE mcs_tiered_storage_provider
  PRIVATE mcs
)
mcs_install_executable (mcs_tiered_storage_provider_directory)

if (MCS_TIERED_STORAGE_PROVIDER_FUSE)
  add_executable (mcs_tiered_storage_provider_fuse Fuse.cpp)
  target_link_libraries (mcs_tiered_storage_provider_fuse
    PRIVATE mcs_tiered_storage_provider
    PRIVATE mcs
  )
  mcs_install_executable (mcs_tiered_storage_provider_fuse)
endif()
