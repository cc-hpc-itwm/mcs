# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_executable (mcs_test_block_device_basics
  basics.cpp
)
target_link_libraries (mcs_test_block_device_basics
  PRIVATE GTest::gtest_main
  PRIVATE mcs_testing
)
gtest_discover_tests (mcs_test_block_device_basics)

add_subdirectory (bin)
