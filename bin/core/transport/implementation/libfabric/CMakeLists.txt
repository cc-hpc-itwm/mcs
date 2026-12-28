# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_executable (mcs_transport_libfabric_provider
  provider.cpp
)
target_link_libraries (mcs_transport_libfabric_provider
  PRIVATE libfabric
  PRIVATE fmt
  PRIVATE mcs
)
mcs_install_diagnostic_executable (
  mcs_transport_libfabric_provider
)

add_executable (mcs_transport_libfabric_client
  client.cpp
)
target_link_libraries (mcs_transport_libfabric_client
  PRIVATE libfabric
  PRIVATE fmt
  PRIVATE mcs
)

mcs_install_diagnostic_executable (
  mcs_transport_libfabric_client
)
