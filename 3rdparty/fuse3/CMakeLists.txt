# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

if (NOT MCS_LIBFUSE_PROVIDER MATCHES "^(AUTO|SYSTEM|BUNDLED)$")
  message (FATAL_ERROR
    "MCS_LIBFUSE_PROVIDER must be AUTO, SYSTEM, or BUNDLED"
  )
endif()

add_library (fuse3 INTERFACE)
if (MCS_FUSE_STORAGE)
  mcs_sdk_pc_metadata (REQUIRES "fuse3 = ${MCS_FUSE_VERSION}")
  mcs_install_3rdparty_library (fuse3)
endif()
mcs_install_license (fuse3)

set (system_fuse_found FALSE)
if (   MCS_LIBFUSE_PROVIDER STREQUAL "AUTO"
    OR MCS_LIBFUSE_PROVIDER STREQUAL "SYSTEM"
   )
  include ("${CMAKE_CURRENT_LIST_DIR}/System.cmake")
endif()

if (NOT system_fuse_found)
  if (MCS_LIBFUSE_PROVIDER STREQUAL "SYSTEM")
    message (FATAL_ERROR
      "MCS_LIBFUSE_PROVIDER=SYSTEM requires "
      "fuse3=${MCS_FUSE_VERSION} "
      "discoverable via pkg-config"
    )
  endif()

  message (STATUS "libfuse ${MCS_FUSE_VERSION}: selected bundled build")
  if (MCS_FUSE_STORAGE)
    set_property (GLOBAL PROPERTY MCS_FUSE_BUNDLED TRUE)
  endif()
  include ("${CMAKE_CURRENT_LIST_DIR}/Bundled.cmake")
endif()
