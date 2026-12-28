# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_install_sdk_library target destination)
  get_target_property (kind "${target}" TYPE)
  if (   NOT kind STREQUAL "STATIC_LIBRARY"
     AND NOT kind STREQUAL "INTERFACE_LIBRARY"
     )
    message (FATAL_ERROR "Not a static or interface library: ${target}")
  endif()

  string (REGEX REPLACE "^mcs_" "" name "${target}")
  set_target_properties (${target} PROPERTIES EXPORT_NAME "${name}")

  install (TARGETS ${target} EXPORT mcs-targets
    ARCHIVE DESTINATION "${destination}"
  )
endfunction()

function (mcs_install_3rdparty_library target)
  if (NOT ARGC EQUAL 1)
    message (FATAL_ERROR
      "mcs_install_3rdparty_library requires exactly one library"
    )
  endif()

  mcs_install_sdk_library ("${target}" "${CMAKE_INSTALL_LIBDIR}")
endfunction()

function (mcs_install_library target)
  if (NOT ARGC EQUAL 1)
    message (FATAL_ERROR "mcs_install_library requires exactly one library")
  endif()

  set (destination "${CMAKE_INSTALL_LIBDIR}")
  mcs_install_sdk_library ("${target}" "${destination}")
  get_target_property (kind "${target}" TYPE)
  if (kind STREQUAL "STATIC_LIBRARY")
    mcs_record_install_file ("${destination}/$<TARGET_FILE_NAME:${target}>")
  endif()
endfunction()

function (mcs_install_sdk_headers)
  cmake_parse_arguments (PARSE_ARGV 0 headers "" "" "FILES")
  if (headers_UNPARSED_ARGUMENTS OR NOT headers_FILES)
    message (FATAL_ERROR "mcs_install_sdk_headers requires FILES")
  endif()

  foreach (header IN LISTS headers_FILES)
    cmake_path (ABSOLUTE_PATH header NORMALIZE OUTPUT_VARIABLE source)
    cmake_path (RELATIVE_PATH source
      BASE_DIRECTORY "${PROJECT_SOURCE_DIR}/include"
      OUTPUT_VARIABLE relative
    )
    if (   relative MATCHES "^\\.\\.(/|$)"
        OR IS_ABSOLUTE "${relative}"
        OR NOT relative MATCHES "^mcs(/|$)"
       )
      message (FATAL_ERROR
        "SDK headers must be under include/mcs: ${source}"
      )
    endif()
    get_filename_component (directory "${relative}" DIRECTORY)
    install (FILES "${source}"
      DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/${directory}"
    )
  endforeach()
  mcs_record_install_directory ("${CMAKE_INSTALL_INCLUDEDIR}/mcs")
endfunction()

function (mcs_package_dependency code)
  set_property (GLOBAL APPEND_STRING PROPERTY MCS_PACKAGE_DEPENDENCIES
    "${code}\n"
  )
endfunction()

function (mcs_sdk_pc_metadata)
  cmake_parse_arguments (PARSE_ARGV 0 metadata
    "" "" "REQUIRES;LIBS;CFLAGS"
  )

  if (metadata_UNPARSED_ARGUMENTS OR metadata_KEYWORDS_MISSING_VALUES)
    message (FATAL_ERROR "Invalid SDK pkg-config metadata: ${ARGV}")
  endif()

  foreach (field IN ITEMS REQUIRES LIBS CFLAGS)
    if (metadata_${field})
      set_property (GLOBAL APPEND PROPERTY MCS_SDK_PC_${field}
        ${metadata_${field}}
      )
    endif()
  endforeach()
endfunction()

function (mcs_install_sdk_package)
  set (destination "${CMAKE_INSTALL_LIBDIR}/cmake/mcs")
  mcs_record_install_directory ("${destination}")
  get_property (MCS_PACKAGE_DEPENDENCIES GLOBAL
    PROPERTY MCS_PACKAGE_DEPENDENCIES
  )
  configure_package_config_file (
    "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/mcs-config.cmake.in"
    "${PROJECT_BINARY_DIR}/mcs-config.cmake"
    INSTALL_DESTINATION "${destination}"
  )
  write_basic_package_version_file (
    "${PROJECT_BINARY_DIR}/mcs-config-version.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
  )
  install (EXPORT mcs-targets NAMESPACE mcs::
    DESTINATION "${destination}"
  )
  install (FILES
    "${PROJECT_BINARY_DIR}/mcs-config.cmake"
    "${PROJECT_BINARY_DIR}/mcs-config-version.cmake"
    DESTINATION "${destination}"
  )

  foreach (library IN LISTS CMAKE_DL_LIBS)
    mcs_sdk_pc_metadata (LIBS "-l${library}")
  endforeach()
  foreach (field IN ITEMS REQUIRES LIBS CFLAGS)
    get_property (entries GLOBAL PROPERTY MCS_SDK_PC_${field})
    list (REMOVE_DUPLICATES entries)
    if (field STREQUAL "REQUIRES")
      list (JOIN entries ", " MCS_PC_${field})
    else()
      list (JOIN entries " " MCS_PC_${field})
    endif()
  endforeach()

  set (MCS_PC_PREFIX "${CMAKE_INSTALL_PREFIX}")
  foreach (directory IN ITEMS LIBDIR INCLUDEDIR)
    set (path "${CMAKE_INSTALL_${directory}}")
    if (NOT IS_ABSOLUTE "${path}")
      set (path "\${prefix}/${path}")
    endif()
    set (MCS_PC_${directory} "${path}")
  endforeach()
  foreach (variable IN ITEMS MCS_PC_PREFIX MCS_PC_LIBDIR MCS_PC_INCLUDEDIR)
    foreach (character IN ITEMS "\\" " " "'" "\"")
      string (REPLACE "${character}" "\\${character}"
        ${variable} "${${variable}}"
      )
    endforeach()
  endforeach()

  configure_file ("${CMAKE_CURRENT_FUNCTION_LIST_DIR}/mcs.pc.in"
    "${PROJECT_BINARY_DIR}/mcs.pc" @ONLY
  )
  install (FILES "${PROJECT_BINARY_DIR}/mcs.pc"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig"
  )
  mcs_record_install_file ("${CMAKE_INSTALL_LIBDIR}/pkgconfig/mcs.pc")
endfunction()
