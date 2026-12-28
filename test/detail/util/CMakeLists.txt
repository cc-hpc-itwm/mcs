# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_util_executable name)
  add_executable (mcs_test_util_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_util_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
    ${ARGN}
  )
endfunction()

function (mcs_test_util name)
  mcs_test_util_executable (${name} ${ARGN})
  gtest_discover_tests (mcs_test_util_${name})
endfunction()

function (mcs_performance_test_util name)
  mcs_test_util_executable (${name} ${ARGN})
  gtest_discover_tests (mcs_test_util_${name}
    PROPERTIES LABELS "MCSUtil_Performance"
  )
endfunction()

mcs_test_util (AbsolutePath)
mcs_test_util (Arguments)
mcs_test_util (Buffer)
mcs_test_util (HeterogeneousMap)
mcs_test_util (Lock)
mcs_test_util (RangesIterator)
mcs_test_util (TemporaryDirectory)
mcs_test_util (TemporaryFile)
mcs_test_util (are_pairwise_disjoint)
mcs_test_util (cast)
mcs_test_util (daemon)
mcs_test_util (divru)
mcs_test_util (fwd_capture)
mcs_test_util (member_AUTO)
mcs_test_util (not_null)
mcs_test_util (select)
mcs_test_util (true_once)

add_executable (mcs_test_util_buffer_Bytes buffer/Bytes.cpp)
target_link_libraries (mcs_test_util_buffer_Bytes
  PRIVATE GTest::gtest_main
  PRIVATE mcs
)
gtest_discover_tests (mcs_test_util_buffer_Bytes)

mcs_performance_test_util (LockPerformance)

add_subdirectory (ASIO)
add_subdirectory (FMT)
add_subdirectory (dlhandle)
add_subdirectory (libraries)
add_subdirectory (read)
add_subdirectory (syscall)
add_subdirectory (type)
