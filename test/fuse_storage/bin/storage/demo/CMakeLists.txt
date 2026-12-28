# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${PROJECT_SOURCE_DIR}/test/cmake/ConfigureTestScript.cmake")

add_executable (mcs_fuse_storage_demo_producer producer.cpp data.cpp)
target_link_libraries (mcs_fuse_storage_demo_producer
  PRIVATE fmt
  PRIVATE mcs
)

add_executable (mcs_fuse_storage_demo_consumer consumer.cpp data.cpp)
target_link_libraries (mcs_fuse_storage_demo_consumer
  PRIVATE fmt
  PRIVATE mcs
)

set (MCS_TEST_FUSE_BIN_FS "$<TARGET_FILE:mcs_fuse_fs>")
set (MCS_TEST_FUSE_BIN_STORAGE_DEMO_PRODUCER
  "$<TARGET_FILE:mcs_fuse_storage_demo_producer>"
)
set (MCS_TEST_FUSE_BIN_STORAGE_DEMO_CONSUMER
  "$<TARGET_FILE:mcs_fuse_storage_demo_consumer>"
)
set (TESTING_BASH_DIRECTORY "${PROJECT_SOURCE_DIR}/testing/bash")

mcs_configure_test_script (test.sh fuse_storage_demo_test_script)

add_test (
  NAME mcs_fuse_bin_storage_demo
  COMMAND "${fuse_storage_demo_test_script}"
)
set_property (TEST mcs_fuse_bin_storage_demo APPEND PROPERTY LABELS "MCSFuse")
