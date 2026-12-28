# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_library (mcs_rpc_bin_ping_protocol STATIC
  Ping.cpp
)
target_link_libraries (mcs_rpc_bin_ping_protocol
  PRIVATE mcs
)

add_executable (mcs_rpc_ping_provider
  Handler.cpp
  server.cpp
)
target_link_libraries (mcs_rpc_ping_provider
  PRIVATE fmt
  PRIVATE mcs
  PRIVATE mcs_rpc_bin_ping_protocol
)
mcs_install_diagnostic_executable (mcs_rpc_ping_provider)

add_executable (mcs_rpc_ping_client
  client.cpp
)
target_link_libraries (mcs_rpc_ping_client
  PRIVATE fmt
  PRIVATE mcs
  PRIVATE mcs_rpc_bin_ping_protocol
)

mcs_install_diagnostic_executable (mcs_rpc_ping_client)
