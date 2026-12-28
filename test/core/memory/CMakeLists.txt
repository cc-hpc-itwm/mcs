# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_core_memory name)
  add_executable (mcs_test_core_memory_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_core_memory_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
  )
  gtest_discover_tests (mcs_test_core_memory_${name})
endfunction()

mcs_test_core_memory (Offset)
mcs_test_core_memory (Range)
mcs_test_core_memory (Size)
