# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_core_manage_storage_in_remote_process name)
endfunction()

add_executable (mcs_test_core_manage_storage_in_remote_process_storage_create
  storage_create.cpp
)
target_link_libraries (mcs_test_core_manage_storage_in_remote_process_storage_create
  PRIVATE mcs_testing
)

add_executable (mcs_test_core_manage_storage_in_remote_process_storage_remove
  storage_remove.cpp
)
target_link_libraries (mcs_test_core_manage_storage_in_remote_process_storage_remove
  PRIVATE mcs
)

add_executable (mcs_test_core_manage_storage_in_remote_process_test
  test.cpp
)
target_link_libraries (mcs_test_core_manage_storage_in_remote_process_test
  PRIVATE GTest::gtest_main
  PRIVATE mcs_testing
)
target_compile_definitions (mcs_test_core_manage_storage_in_remote_process_test
  PRIVATE -DMCS_TEST_CORE_TEST_MANAGE_STORAGE_IN_REMOTE_PROCESS_STORAGE_CREATE="$<TARGET_FILE:mcs_test_core_manage_storage_in_remote_process_storage_create>"
  PRIVATE -DMCS_TEST_CORE_TEST_MANAGE_STORAGE_IN_REMOTE_PROCESS_STORAGE_REMOVE="$<TARGET_FILE:mcs_test_core_manage_storage_in_remote_process_storage_remove>"
)
gtest_discover_tests (mcs_test_core_manage_storage_in_remote_process_test)
