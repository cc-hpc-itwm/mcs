# Copyright (C) 2025-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

pkg_check_modules (LIBFABRIC
  REQUIRED
  IMPORTED_TARGET
  GLOBAL
  "libfabric>=${MCS_MINIMAL_LIBFABRIC_VERSION}"
)

add_library (libfabric INTERFACE)
target_link_libraries (libfabric INTERFACE PkgConfig::LIBFABRIC)

mcs_package_dependency (
  "pkg_check_modules (LIBFABRIC QUIET IMPORTED_TARGET GLOBAL
  \"libfabric=${LIBFABRIC_VERSION}\"
)
if (NOT LIBFABRIC_FOUND)
  set (mcs_FOUND FALSE)
  set (mcs_NOT_FOUND_MESSAGE \"MCS requires libfabric=${LIBFABRIC_VERSION}\")
  return()
endif()"
)
mcs_sdk_pc_metadata (REQUIRES "libfabric = ${LIBFABRIC_VERSION}")
mcs_install_3rdparty_library (libfabric)
mcs_install_license (libfabric)
