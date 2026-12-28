# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${PROJECT_SOURCE_DIR}/test/cmake/ConfigureTestScript.cmake")

set (MCS_TEST_FUSE_BIN_FS "$<TARGET_FILE:mcs_fuse_fs>")
set (TESTING_BASH_DIRECTORY "${PROJECT_SOURCE_DIR}/testing/bash")

add_subdirectory (detail)

mcs_configure_test_script (test.sh fuse_filesystem_test_script)

add_test (
  NAME mcs_fuse_fs
  COMMAND "${fuse_filesystem_test_script}"
    "$<TARGET_FILE:mcs_test_fuse_detail_VirtualArguments>"
)
set_property (TEST mcs_fuse_fs APPEND PROPERTY LABELS "MCSFuse")

add_subdirectory (storage)
