# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${PROJECT_SOURCE_DIR}/cmake/ThirdParty.cmake")

mcs_add_3rdparty (asio WHEN TRUE REQUIRES threads)
mcs_add_3rdparty (fmt WHEN TRUE)
mcs_add_3rdparty (fuse3 WHEN ${MCS_FUSE_STORAGE} REQUIRES threads)
mcs_add_3rdparty (gtest WHEN ${MCS_TEST} REQUIRES threads)
mcs_add_3rdparty (libfabric
  WHEN ${MCS_TRANSPORT_LIBFABRIC}
  REQUIRES pkgconfig
)
mcs_add_3rdparty (pkgconfig DEPENDENCY_ONLY DIRECTORY_SCOPE)
mcs_add_3rdparty (threads DEPENDENCY_ONLY)

mcs_load_3rdparty()
