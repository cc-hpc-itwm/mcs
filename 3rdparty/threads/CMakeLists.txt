# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

find_package (Threads REQUIRED GLOBAL)
mcs_package_dependency ("find_dependency (Threads)")

if (CMAKE_THREAD_LIBS_INIT)
  mcs_sdk_pc_metadata (LIBS "${CMAKE_THREAD_LIBS_INIT}")

  if (CMAKE_THREAD_LIBS_INIT STREQUAL "-pthread")
    mcs_sdk_pc_metadata (CFLAGS -pthread)
  endif()
endif()
