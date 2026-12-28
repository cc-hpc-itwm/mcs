# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_util_type name)
  add_executable (mcs_test_util_type_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_util_type_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
    ${ARGN}
  )
  gtest_discover_tests (mcs_test_util_type_${name})
endfunction()

mcs_test_util_type (At)
mcs_test_util_type (Size)
mcs_test_util_type (ID)
mcs_test_util_type (Index)
mcs_test_util_type (List)
mcs_test_util_type (Tag)
