# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include (GNUInstallDirs)
include (CMakePackageConfigHelpers)

string (REGEX REPLACE "/$" "" configured_prefix "${CMAKE_INSTALL_PREFIX}")
string (CONFIGURE [[
if (NOT "${CMAKE_INSTALL_COMPONENT}" STREQUAL "")
  message (FATAL_ERROR
    "Component-specific installations are not supported. "
    "Configure MCS_INSTALL_RUNTIME and/or MCS_INSTALL_SDK, then "
    "please run cmake --install without --component."
  )
endif()
if (NOT CMAKE_INSTALL_PREFIX STREQUAL [==[@configured_prefix@]==])
  message (FATAL_ERROR
    "Installation prefix overrides are not supported. "
    "Set --install-prefix at configure time or use DESTDIR for staging."
  )
endif()
]] install_checks @ONLY)
install (CODE "${install_checks}" ALL_COMPONENTS)

if (MCS_INSTALL_RUNTIME)
  include ("${CMAKE_CURRENT_LIST_DIR}/install/Executable.cmake")
else()
  function (mcs_install_executable target)
  endfunction()

  function (mcs_install_diagnostic_executable target)
  endfunction()
endif()

if (MCS_INSTALL_SDK)
  include ("${CMAKE_CURRENT_LIST_DIR}/install/SDK.cmake")
else()
  function (mcs_install_library)
  endfunction()

  function (mcs_install_3rdparty_library)
  endfunction()

  function (mcs_install_sdk_headers)
  endfunction()

  function (mcs_package_dependency)
  endfunction()

  function (mcs_sdk_pc_metadata)
  endfunction()

  function (mcs_install_sdk_package)
  endfunction()
endif()

if (MCS_INSTALL_RUNTIME OR MCS_INSTALL_SDK)
  include ("${CMAKE_CURRENT_LIST_DIR}/install/Inventory.cmake")
  include ("${CMAKE_CURRENT_LIST_DIR}/install/Documentation.cmake")
  set (mcs_license_directory "${CMAKE_INSTALL_DATADIR}/licenses/mcs")
  mcs_install_common_file ("${PROJECT_SOURCE_DIR}/LICENSE"
    "${mcs_license_directory}" MCS_OWNED
  )
else()
  function (mcs_install_documentation document)
  endfunction()

  function (mcs_install_license)
  endfunction()

  function (mcs_record_install_file path)
  endfunction()

  function (mcs_record_install_directory path)
  endfunction()

  function (mcs_generate_install_inventory output_directory)
  endfunction()
endif()
