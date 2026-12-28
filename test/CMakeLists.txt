# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

find_package (gtest REQUIRED)
include (GoogleTest)

foreach (target IN ITEMS
    mcs_core mcs_rpc mcs_util mcs_util_filesystem mcs_fuse
    mcs_core_storage_c_api mcs_tiered_storage_control_client
    mcs_testing_RPC mcs_testing_block_device mcs_testing_core
    mcs_testing_syscall mcs_testing_timing
    mcs_testing_tiered_storage_workflow
)
  if (TARGET ${target})
    message (FATAL_ERROR "Obsolete build target: ${target}")
  endif()
endforeach()

add_subdirectory (core)
add_subdirectory (install)
add_subdirectory (testing)
add_subdirectory (detail/nonstd)
add_subdirectory (detail/rpc)
add_subdirectory (detail/serialization)
add_subdirectory (detail/util)

add_test (
  NAME MCSThirdParty.dependencies
  COMMAND "${CMAKE_COMMAND}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DBINARY_ROOT=${CMAKE_CURRENT_BINARY_DIR}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ThirdParty.cmake"
)
set_tests_properties (MCSThirdParty.dependencies PROPERTIES TIMEOUT 30)

add_test (
  NAME MCSFuse.option_dependencies
  COMMAND "${CMAKE_COMMAND}"
    "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}"
    "-DBINARY_ROOT=${CMAKE_CURRENT_BINARY_DIR}"
    "-DGENERATOR=${CMAKE_GENERATOR}"
    "-DC_COMPILER=${CMAKE_C_COMPILER}"
    "-DCXX_COMPILER=${CMAKE_CXX_COMPILER}"
    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/FuseOptions.cmake"
)
set_tests_properties (
  MCSFuse.option_dependencies PROPERTIES TIMEOUT 75
)

if (MCS_BLOCK_DEVICE)
  add_subdirectory (block_device)
endif()

if (MCS_SHARE_SERVICE)
  add_subdirectory (share_service)
endif()

if (MCS_TIERED_STORAGE)
  add_subdirectory (tiered_storage)
endif()

if (MCS_FUSE_STORAGE)
  add_subdirectory (fuse_storage)
endif()
