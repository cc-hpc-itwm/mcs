# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

cmake_minimum_required (VERSION 3.28)

project (mcs_consumer LANGUAGES CXX)
enable_testing()

if (MCS_EXPECT_MISSING_DEPENDENCY)
  find_package (mcs QUIET)
  if (mcs_FOUND)
    message (FATAL_ERROR
      "Missing or incompatible ${MCS_EXPECT_MISSING_DEPENDENCY} was accepted"
    )
  endif()
  if (DEFINED MCS_EXPECT_DEPENDENCY_ERROR
      AND NOT mcs_NOT_FOUND_MESSAGE STREQUAL MCS_EXPECT_DEPENDENCY_ERROR)
    message (FATAL_ERROR "Unexpected missing-dependency reason: "
      "${mcs_NOT_FOUND_MESSAGE}"
    )
  endif()
  return()
endif()

find_package (mcs QUIET COMPONENTS nonexistent)
if (mcs_FOUND)
  message (FATAL_ERROR "Unknown required component was accepted")
endif()
find_package (mcs ${MCS_EXPECTED_VERSION} EXACT REQUIRED)
find_package (mcs REQUIRED)

get_target_property (fmt_kind fmt::fmt TYPE)
if (NOT fmt_kind STREQUAL "STATIC_LIBRARY")
  message (FATAL_ERROR "The bundled fmt library must be static")
endif()

set (expected_targets mcs::mcs mcs::config mcs::asio)

if (MCS_EXPECT_FUSE_STORAGE)
  list (APPEND expected_targets mcs::fuse3)
endif()

if (MCS_EXPECT_LIBFABRIC)
  list (APPEND expected_targets mcs::libfabric)
endif()

foreach (target IN LISTS expected_targets)
  if (NOT TARGET ${target})
    message (FATAL_ERROR "Missing installed target: ${target}")
  endif()
endforeach()

foreach (target IN ITEMS
    core rpc util core_storage_c_api tiered_storage_control_client
)
  if (TARGET mcs::${target})
    message (FATAL_ERROR "Obsolete installed target: mcs::${target}")
  endif()
endforeach()

foreach (feature IN ITEMS
    block_device fuse_storage libfabric share_service tiered_storage
)
  string (TOUPPER "${feature}" option)
  if (MCS_EXPECT_${option} AND NOT mcs_${feature}_FOUND)
    message (FATAL_ERROR "Missing enabled feature: ${feature}")
  elseif (NOT MCS_EXPECT_${option} AND mcs_${feature}_FOUND)
    message (FATAL_ERROR "Unexpected disabled feature: ${feature}")
  endif()

  if (MCS_EXPECT_${option})
    find_package (mcs REQUIRED COMPONENTS ${feature})
  else()
    find_package (mcs QUIET COMPONENTS ${feature})
    if (mcs_FOUND)
      message (FATAL_ERROR "Disabled feature was accepted: ${feature}")
    endif()
    find_package (mcs REQUIRED)
  endif()
endforeach()

get_target_property (features mcs::config INTERFACE_COMPILE_FEATURES)
if (NOT "cxx_std_${MCS_EXPECTED_CXX_STANDARD}" IN_LIST features)
  message (FATAL_ERROR "Installed C++ standard requirement is missing")
endif()
get_target_property (options mcs::config INTERFACE_COMPILE_OPTIONS)
if ("-Werror" IN_LIST options)
  message (FATAL_ERROR "Build-only warning policy leaked into installed SDK")
endif()

function (consumer name)
  add_executable (${name} ${name}.cpp)
  target_link_libraries (${name} PRIVATE
    mcs::mcs ${ARGN}
  )
  add_test (NAME ${name} COMMAND ${name})
  set_tests_properties (${name} PROPERTIES TIMEOUT 20)
endfunction()

consumer (basic)
if (MCS_EXPECT_BLOCK_DEVICE)
  consumer (block_device)
endif()

add_library (dynamic_linking_library SHARED library.cpp)
target_link_libraries (dynamic_linking_library PRIVATE mcs::config)
consumer (dynamic_linking)
if (CMAKE_DL_LIBS)
  target_link_libraries (dynamic_linking PRIVATE ${CMAKE_DL_LIBS})
endif()
target_compile_definitions (dynamic_linking PRIVATE
  "MCS_TEST_LIBRARY=\"$<TARGET_FILE:dynamic_linking_library>\""
)
add_dependencies (dynamic_linking dynamic_linking_library)

if (MCS_EXPECT_TIERED_STORAGE)
  consumer (tiered)
endif()

if (MCS_EXPECT_FUSE_STORAGE)
  consumer (fuse_storage)
endif()

if (MCS_EXPECT_LIBFABRIC)
  consumer (fabric)
endif()
