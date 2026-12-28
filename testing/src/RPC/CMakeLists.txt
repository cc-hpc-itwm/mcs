# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${CMAKE_CURRENT_LIST_DIR}/options.cmake")

target_sources (mcs_testing PRIVATE ProtocolState.cpp)
set_property (SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/ProtocolState.cpp"
  TARGET_DIRECTORY mcs_testing
  APPEND PROPERTY COMPILE_DEFINITIONS
  "MCS_TESTING_RPC_IP_VERSION=${MCS_TESTING_RPC_IP_VERSION}"
)
