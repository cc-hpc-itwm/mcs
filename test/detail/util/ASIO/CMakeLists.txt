# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_util_ASIO name)
  add_executable (mcs_test_util_ASIO_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_util_ASIO_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
  )
  gtest_discover_tests (mcs_test_util_ASIO_${name})
endfunction()

mcs_test_util_ASIO (Endpoint)
