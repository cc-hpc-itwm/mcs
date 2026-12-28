# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_subdirectory (manage_storage_in_remote_process)
add_subdirectory (manage_segments_in_remote_process)
add_subdirectory (memory)
add_subdirectory (share_between_processes)
add_subdirectory (storage)
add_subdirectory (transport)

function (mcs_test_core name)
  add_executable (mcs_test_core_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_test_core_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
    ${ARGN}
  )
  gtest_discover_tests (mcs_test_core_${name})
endfunction()

mcs_test_core (segment_create)
mcs_test_core (share_in_the_same_process)
mcs_test_core (storage_management)

add_subdirectory (bin/transport/implementation/ASIO)
