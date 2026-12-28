# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_executable (mcs_share_service_provider provider.cpp)
target_link_libraries (mcs_share_service_provider
  PRIVATE fmt
  PRIVATE mcs
)
mcs_install_executable (mcs_share_service_provider)

add_executable (mcs_share_service_create create.cpp)
target_link_libraries (mcs_share_service_create
  PRIVATE fmt
  PRIVATE mcs
)
mcs_install_executable (mcs_share_service_create)

add_executable (mcs_share_service_remove remove.cpp)
target_link_libraries (mcs_share_service_remove
  PRIVATE fmt
  PRIVATE mcs
)
mcs_install_executable (mcs_share_service_remove)

add_executable (mcs_share_service_cat cat.cpp)
target_link_libraries (mcs_share_service_cat
  PRIVATE fmt
  PRIVATE mcs
)
mcs_install_executable (mcs_share_service_cat)

add_executable (mcs_share_service_write write.cpp)
target_link_libraries (mcs_share_service_write
  PRIVATE fmt
  PRIVATE mcs
)
mcs_install_executable (mcs_share_service_write)

add_executable (mcs_share_service_tcp_provider tcp_provider.c)
target_link_libraries (mcs_share_service_tcp_provider
  PRIVATE mcs
)

mcs_install_executable (mcs_share_service_tcp_provider)
