# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${PROJECT_SOURCE_DIR}/test/cmake/ConfigureTestScript.cmake")

set (TEST_RPC_BIN_PING_PROVIDER "$<TARGET_FILE:mcs_rpc_ping_provider>")
set (TEST_RPC_BIN_PING_CLIENT "$<TARGET_FILE:mcs_rpc_ping_client>")
set (TESTING_BASH_DIRECTORY "${PROJECT_SOURCE_DIR}/testing/bash")

mcs_configure_test_script (test.sh ping_test_script)

add_test (
  NAME mcs_rpc_bin_ping
  COMMAND "${ping_test_script}"
)
