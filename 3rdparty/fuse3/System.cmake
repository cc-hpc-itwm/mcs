# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

find_package (PkgConfig QUIET)
if (PkgConfig_FOUND)
  pkg_check_modules (fuse3 QUIET IMPORTED_TARGET GLOBAL
    fuse3=${MCS_FUSE_VERSION}
  )
endif()

if (TARGET PkgConfig::fuse3)
  set (system_fuse_found TRUE)
  message (STATUS "libfuse ${MCS_FUSE_VERSION}: selected system installation")
  target_link_libraries (fuse3 INTERFACE PkgConfig::fuse3)
endif()

if (system_fuse_found AND MCS_FUSE_STORAGE)
  mcs_package_dependency (
    "find_dependency (PkgConfig)
pkg_check_modules (fuse3 QUIET IMPORTED_TARGET GLOBAL
  fuse3=${MCS_FUSE_VERSION})
if (NOT fuse3_FOUND)
  set (mcs_FOUND FALSE)
  set (mcs_NOT_FOUND_MESSAGE \"MCS requires fuse3=${MCS_FUSE_VERSION}\")
  return()
endif()"
  )
endif()
