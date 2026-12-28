# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_executable (mcs_transport_asio_provider
  provider.cpp
)
target_link_libraries (mcs_transport_asio_provider
  PRIVATE fmt
  PRIVATE mcs
)
mcs_install_diagnostic_executable (
  mcs_transport_asio_provider
)

add_executable (mcs_transport_asio_client
  client.cpp
)
target_link_libraries (mcs_transport_asio_client
  PRIVATE fmt
  PRIVATE mcs
)

mcs_install_diagnostic_executable (
  mcs_transport_asio_client
)
