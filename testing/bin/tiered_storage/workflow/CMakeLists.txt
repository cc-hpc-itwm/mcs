# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

if (MCS_FUSE_STORAGE)
  add_executable (mcs_testing_tiered_storage_workflow_runner
    runner.cpp
  )
  target_include_directories (mcs_testing_tiered_storage_workflow_runner
    PRIVATE "${PROJECT_SOURCE_DIR}/bin/tiered_storage/control/include"
  )
  target_link_libraries (mcs_testing_tiered_storage_workflow_runner
    PRIVATE mcs_testing
    PRIVATE mcs_tiered_storage_bin
  )
endif()
