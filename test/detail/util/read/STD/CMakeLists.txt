# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_util_read_STD name)
  add_executable (mcs_test_util_read_STD_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_util_read_STD_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
    ${ARGN}
  )
  gtest_discover_tests (mcs_test_util_read_STD_${name})
endfunction()

mcs_test_util_read_STD (list)
mcs_test_util_read_STD (optional)
mcs_test_util_read_STD (tuple)
mcs_test_util_read_STD (variant)
mcs_test_util_read_STD (vector)
