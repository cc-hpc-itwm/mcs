# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${SOURCE_DIR}/test/install/TemporaryDirectory.cmake")

make_temporary_directory (workspace "${BINARY_ROOT}/filesystem-option")

foreach (missing IN ITEMS MCS_FUSE_STORAGE MCS_TIERED_STORAGE)
  set (fuse ON)
  set (tiered_storage ON)
  if (missing STREQUAL "MCS_FUSE_STORAGE")
    set (fuse OFF)
  else()
    set (tiered_storage OFF)
  endif()

  execute_process (
    COMMAND "${CMAKE_COMMAND}" -S "${SOURCE_DIR}"
      -B "${workspace}/${missing}"
      -G "${GENERATOR}"
      "-DCMAKE_C_COMPILER=${C_COMPILER}"
      "-DCMAKE_CXX_COMPILER=${CXX_COMPILER}"
      -DMCS_TIERED_STORAGE_PROVIDER_FUSE=ON
      "-DMCS_FUSE_STORAGE=${fuse}"
      "-DMCS_TIERED_STORAGE=${tiered_storage}"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
    TIMEOUT 30
  )
  if (   result STREQUAL "0"
     OR  NOT "${output}${error}"
             MATCHES
             "MCS_TIERED_STORAGE_PROVIDER_FUSE requires ${missing}"
     )
    message (FATAL_ERROR
      "Missing ${missing}: expected configuration failure, got ${result}\n"
      "${output}\n${error}"
    )
  endif()

  file (READ "${workspace}/${missing}/CMakeCache.txt" cache)

  if (  NOT cache MATCHES "MCS_TIERED_STORAGE_PROVIDER_FUSE:BOOL=ON"
     OR NOT cache MATCHES "${missing}:BOOL=OFF"
     )
    message (FATAL_ERROR "Configuration changed the requested options")
  endif()
endforeach()

file (REMOVE_RECURSE "${workspace}")
