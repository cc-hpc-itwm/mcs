# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_sources (mcs_testing
  PRIVATE UniqID.cpp
  PRIVATE UniqTemporaryDirectory.cpp
  PRIVATE random/Test.cpp
  PRIVATE random/random_device.cpp
  PRIVATE random/seed.cpp
  PRIVATE random/value/CIdent.cpp
  PRIVATE random/value/bool.cpp
  PRIVATE random/value/UTIL/string.cpp
)

add_subdirectory (RPC)
add_subdirectory (core)
add_subdirectory (syscall)

if (MCS_BLOCK_DEVICE)
  add_subdirectory (block_device)
endif()

if (MCS_TIERED_STORAGE)
  add_subdirectory (tiered_storage)
endif()
