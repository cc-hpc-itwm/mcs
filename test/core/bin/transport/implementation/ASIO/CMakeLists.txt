# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${PROJECT_SOURCE_DIR}/test/cmake/ConfigureTestScript.cmake")

set (MCS_TEST_TRANSPORT_ASIO_BENCH_PROVIDER
  "$<TARGET_FILE:mcs_transport_asio_provider>"
)
set (MCS_TEST_TRANSPORT_ASIO_BENCH_CLIENT
  "$<TARGET_FILE:mcs_transport_asio_client>"
)
set (TESTING_BASH_DIRECTORY "${PROJECT_SOURCE_DIR}/testing/bash")

mcs_configure_test_script (test.sh asio_transport_test_script)

add_test (
  NAME mcs_transport_asio_tcp
  COMMAND "${asio_transport_test_script}" tcp
)
add_test (
  NAME mcs_transport_asio_local_stream
  COMMAND "${asio_transport_test_script}" local_stream
)
