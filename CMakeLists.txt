# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

cmake_minimum_required (VERSION 3.28)

project (mcs VERSION 0.10 LANGUAGES CXX C)

###########################################################################

if (NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
  message (FATAL_ERROR "MCS supports Linux only: Got '${CMAKE_SYSTEM_NAME}'.")
endif()

###########################################################################

add_library (mcs STATIC)

###########################################################################

set (MCS_ASIO_VERSION "1.39.0")
set (MCS_FMT_VERSION "12.2.1")
set (MCS_FUSE_VERSION "3.18.3")
set (MCS_GTEST_VERSION "1.18.0")
set (MCS_MINIMAL_LIBFABRIC_VERSION "1.11.0")

###########################################################################

set (MCS_CXX_STANDARD "20" CACHE STRING "['20' | '23' | '26']")
set_property (CACHE MCS_CXX_STANDARD PROPERTY STRINGS "20" "23" "26")

option (MCS_WARNINGS "enable compiler warnings" OFF)
option (MCS_TEST "build tests and the internal testing utilities" OFF)
option (MCS_INSTALL_RUNTIME "install command-line tools and runtime" ON)
option (MCS_INSTALL_SDK "install public libraries and development files" ON)
option (MCS_TRANSPORT_LIBFABRIC "support libfabric for data transport" OFF)
option (MCS_FUSE_STORAGE "present mutable storage through FUSE" OFF)
set (MCS_LIBFUSE_PROVIDER "AUTO" CACHE STRING "libfuse provider")
set_property (CACHE MCS_LIBFUSE_PROVIDER PROPERTY STRINGS AUTO SYSTEM BUNDLED)
option (MCS_BLOCK_DEVICE "build the block device component" ON)
option (MCS_SHARE_SERVICE "build the share service component" ON)
option (MCS_TIERED_STORAGE "build the tiered storage component" ON)
option (MCS_TIERED_STORAGE_PROVIDER_FUSE "build the tiered storage FUSE provider" OFF)

if (MCS_TIERED_STORAGE_PROVIDER_FUSE AND NOT MCS_TIERED_STORAGE)
  message (FATAL_ERROR
    "MCS_TIERED_STORAGE_PROVIDER_FUSE requires MCS_TIERED_STORAGE"
  )
endif()
if (MCS_TIERED_STORAGE_PROVIDER_FUSE AND NOT MCS_FUSE_STORAGE)
  message (FATAL_ERROR "MCS_TIERED_STORAGE_PROVIDER_FUSE requires MCS_FUSE_STORAGE")
endif()

###########################################################################

include (cmake/Install.cmake)
include (cmake/Config.cmake)

###########################################################################

add_subdirectory (3rdparty)
add_subdirectory (bin)
add_subdirectory (include)
add_subdirectory (share)
add_subdirectory (src)

###########################################################################

mcs_install_library (mcs)
mcs_install_sdk_package()

###########################################################################

if (MCS_TEST)
  mcs_generate_install_inventory ("${PROJECT_BINARY_DIR}/test/install")
  enable_testing()
  add_subdirectory (testing)
  add_subdirectory (test)
endif()
