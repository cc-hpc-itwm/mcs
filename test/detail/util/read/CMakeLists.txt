# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_util_read name)
  add_executable (mcs_test_util_read_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_util_read_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
    ${ARGN}
  )
  gtest_discover_tests (mcs_test_util_read_${name})
endfunction()

mcs_test_util_read (State)
mcs_test_util_read (integer)
mcs_test_util_read (intrusive)
mcs_test_util_read (one_of)
mcs_test_util_read (prefix)
mcs_test_util_read (string)

add_subdirectory (STD)
