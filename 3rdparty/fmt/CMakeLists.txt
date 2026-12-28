# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include (FetchContent)

FetchContent_Declare (fmt
  GIT_REPOSITORY https://github.com/fmtlib/fmt.git
  GIT_TAG        ${MCS_FMT_VERSION}
  GIT_SHALLOW    TRUE
  SOURCE_DIR     ${CMAKE_BINARY_DIR}/3rdparty/fmt
  OVERRIDE_FIND_PACKAGE
)
set (FMT_DOC OFF)
if (MCS_INSTALL_SDK)
  set (FMT_INSTALL ON)
else()
  set (FMT_INSTALL OFF)
endif()
set (FMT_TEST OFF)
set (FMT_FUZZ OFF)
set (FMT_CUDA_TEST OFF)
set (FMT_OS OFF)
set (FMT_MODULE OFF)
set (FMT_SYSTEM_HEADERS ON)
set (FMT_UNICODE ON)
set (BUILD_SHARED_LIBS OFF)
FetchContent_MakeAvailable (fmt)
set_target_properties (fmt PROPERTIES POSITION_INDEPENDENT_CODE ON)
mcs_package_dependency (
  "find_dependency (fmt ${MCS_FMT_VERSION} EXACT CONFIG)"
)
mcs_sdk_pc_metadata (REQUIRES "fmt = ${MCS_FMT_VERSION}")
mcs_install_license (fmt)
