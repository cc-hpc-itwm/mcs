# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_install_common_file source destination)
  install (FILES "${source}" DESTINATION "${destination}")

  if (ARGC GREATER 2 AND ARGV2 STREQUAL "MCS_OWNED")
    get_filename_component (name "${source}" NAME)
    if (destination STREQUAL ".")
      mcs_record_install_file ("${name}")
    else()
      mcs_record_install_directory ("${destination}")
    endif()
  endif()
endfunction()

function (mcs_install_documentation document)
  if (NOT ARGC EQUAL 1)
    message (FATAL_ERROR "mcs_install_documentation requires exactly one path")
  endif()

  get_filename_component (source "${document}" ABSOLUTE)
  file (RELATIVE_PATH relative "${PROJECT_SOURCE_DIR}" "${source}")
  if (relative MATCHES "^share/doc/mcs/(.+)$")
    get_filename_component (directory "${CMAKE_MATCH_1}" DIRECTORY)
    set (destination "${CMAKE_INSTALL_DOCDIR}/${directory}")
  else()
    message (FATAL_ERROR "Documentation must be inside share/doc/mcs/")
  endif()

  mcs_install_common_file ("${source}" "${destination}" MCS_OWNED)
endfunction()

function (mcs_install_license package)
  if (NOT ARGC EQUAL 1 OR package STREQUAL "")
    message (FATAL_ERROR "mcs_install_license requires one package folder")
  endif()

  install (DIRECTORY "${PROJECT_SOURCE_DIR}/share/licenses/mcs/${package}"
    DESTINATION "${mcs_license_directory}"
  )
endfunction()
