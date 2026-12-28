# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_subdirectory (ASIO)

if (MCS_TRANSPORT_LIBFABRIC)
  add_subdirectory (libfabric)
endif()
