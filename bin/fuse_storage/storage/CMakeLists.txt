# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_executable (mcs_fuse_storage_fs_distribution distribution.cpp)
target_link_libraries (mcs_fuse_storage_fs_distribution
  PRIVATE fmt
  PRIVATE mcs
)
mcs_install_executable (mcs_fuse_storage_fs_distribution)
