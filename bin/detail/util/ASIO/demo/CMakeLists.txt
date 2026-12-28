# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_executable (mcs_util_ASIO_demo_provider provider.cpp)
add_executable (mcs_util_ASIO_demo_client client.cpp)
target_link_libraries (mcs_util_ASIO_demo_provider
  PRIVATE asio
  PRIVATE mcs
  PRIVATE fmt
)
target_link_libraries (mcs_util_ASIO_demo_client
  PRIVATE asio
  PRIVATE mcs
  PRIVATE fmt
)
