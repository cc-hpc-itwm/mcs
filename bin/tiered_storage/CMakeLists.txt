# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_library (mcs_tiered_storage_bin STATIC)
target_include_directories (mcs_tiered_storage_bin
  PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

add_subdirectory (src)
add_subdirectory (control)
add_subdirectory (provider)
