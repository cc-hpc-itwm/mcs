# Copyright (C) 2024-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_util_FMT name)
  add_executable (mcs_test_util_FMT_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_util_FMT_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
    ${ARGN}
  )
  gtest_discover_tests (mcs_test_util_FMT_${name})
endfunction()

mcs_test_util_FMT (Concepts)
mcs_test_util_FMT (WriteFileFailed)
