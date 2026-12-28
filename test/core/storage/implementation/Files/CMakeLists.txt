# Copyright (C) 2024-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_core_storage_implementation_Files name)
  add_executable (mcs_test_core_storage_implementation_Files_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_core_storage_implementation_Files_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
  )
  gtest_discover_tests (mcs_test_core_storage_implementation_Files_${name})
endfunction()

mcs_test_core_storage_implementation_Files (PrefixContainsNonSegmentFile)
