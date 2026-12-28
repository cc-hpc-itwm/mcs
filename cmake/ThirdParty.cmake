# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_parse_3rdparty_boolean package keyword value output)
  string (TOUPPER "${value}" boolean)
  if (boolean MATCHES "^(ON|TRUE|YES|Y|1)$")
    set (${output} TRUE PARENT_SCOPE)
  elseif (boolean MATCHES "^(OFF|FALSE|NO|N|0)$")
    set (${output} FALSE PARENT_SCOPE)
  else()
    message (FATAL_ERROR
      "${package}: ${keyword} must be a boolean, got '${value}'"
    )
  endif()
endfunction()

# WHEN accepts one boolean. WHEN_ANY accepts one or more booleans and enables
# the package if at least one is true.
#
function (mcs_add_3rdparty package)
  cmake_parse_arguments (PARSE_ARGV 1 definition
    "DEPENDENCY_ONLY;DIRECTORY_SCOPE"
    "WHEN" "WHEN_ANY;REQUIRES"
  )

  if (  definition_UNPARSED_ARGUMENTS
     OR definition_KEYWORDS_MISSING_VALUES
     )
    message (FATAL_ERROR "Invalid third-party definition: ${ARGV}")
  endif()

  if (DEFINED definition_WHEN AND DEFINED definition_WHEN_ANY)
    message (FATAL_ERROR
      "${package}: WHEN and WHEN_ANY cannot be combined"
    )
  endif()

  foreach (keyword IN ITEMS WHEN WHEN_ANY)
    if (definition_DEPENDENCY_ONLY AND DEFINED definition_${keyword})
      message (FATAL_ERROR
        "${package}: DEPENDENCY_ONLY cannot be combined with ${keyword}"
      )
    endif()
  endforeach()

  if (   NOT definition_DEPENDENCY_ONLY
     AND NOT DEFINED definition_WHEN
     AND NOT DEFINED definition_WHEN_ANY
     )
    message (FATAL_ERROR
      "${package}: selection requires WHEN, WHEN_ANY, or DEPENDENCY_ONLY"
    )
  endif()

  set (enabled FALSE)
  if (DEFINED definition_WHEN)
    mcs_parse_3rdparty_boolean (
      "${package}" WHEN "${definition_WHEN}" enabled
    )
  elseif (DEFINED definition_WHEN_ANY)
    if (definition_WHEN_ANY STREQUAL "")
      message (FATAL_ERROR
        "${package}: WHEN_ANY requires at least one boolean"
      )
    endif()
    foreach (value IN LISTS definition_WHEN_ANY)
      mcs_parse_3rdparty_boolean ("${package}" WHEN_ANY "${value}" active)
      if (active)
        set (enabled TRUE)
      endif()
    endforeach()
  endif()

  get_property (packages DIRECTORY PROPERTY MCS_3RDPARTY_PACKAGES)

  if (package IN_LIST packages)
    message (FATAL_ERROR "Duplicate third-party definition: ${package}")
  endif()

  set_property (DIRECTORY APPEND PROPERTY MCS_3RDPARTY_PACKAGES "${package}")
  set_property (DIRECTORY PROPERTY MCS_3RDPARTY_${package}_WHEN "${enabled}")

  foreach (field IN ITEMS DEPENDENCY_ONLY DIRECTORY_SCOPE REQUIRES)
    if (field IN_LIST ARGN)
      set_property (DIRECTORY PROPERTY MCS_3RDPARTY_${package}_${field}
        "${definition_${field}}"
      )
    endif()
  endforeach()
endfunction()

function (mcs_visit_3rdparty package)
  if (NOT package IN_LIST mcs_thirdparty_packages)
    message (FATAL_ERROR "Unknown third-party dependency: ${package}")
  endif()

  if (package IN_LIST mcs_thirdparty_ordered)
    return()
  endif()

  if (package IN_LIST mcs_thirdparty_visiting)
    message (FATAL_ERROR
      "Third-party dependency cycle: ${mcs_thirdparty_visiting};${package}"
    )
  endif()

  list (APPEND mcs_thirdparty_visiting "${package}")

  get_property (dependencies DIRECTORY
    PROPERTY MCS_3RDPARTY_${package}_REQUIRES
  )

  foreach (dependency IN LISTS dependencies)
    mcs_visit_3rdparty ("${dependency}")
  endforeach()

  list (APPEND mcs_thirdparty_ordered "${package}")

  set (mcs_thirdparty_ordered "${mcs_thirdparty_ordered}" PARENT_SCOPE)
endfunction()

# Keep add_subdirectory in this directory scope for dependency output
# variables.
macro (mcs_load_3rdparty)
  get_property (mcs_thirdparty_packages DIRECTORY
    PROPERTY MCS_3RDPARTY_PACKAGES
  )
  set (mcs_thirdparty_ordered "")
  set (mcs_thirdparty_visiting "")

  foreach (mcs_thirdparty_package IN LISTS mcs_thirdparty_packages)
    get_property (mcs_thirdparty_dependency_only DIRECTORY
      PROPERTY MCS_3RDPARTY_${mcs_thirdparty_package}_DEPENDENCY_ONLY
    )

    if (mcs_thirdparty_dependency_only)
      continue()
    endif()

    get_property (mcs_thirdparty_when DIRECTORY
      PROPERTY MCS_3RDPARTY_${mcs_thirdparty_package}_WHEN
    )

    if (NOT mcs_thirdparty_when)
      continue()
    endif()

    mcs_visit_3rdparty ("${mcs_thirdparty_package}")
  endforeach()

  foreach (mcs_thirdparty_package IN LISTS mcs_thirdparty_ordered)
    get_property (mcs_thirdparty_directory_scope DIRECTORY
      PROPERTY MCS_3RDPARTY_${mcs_thirdparty_package}_DIRECTORY_SCOPE
    )

    if (mcs_thirdparty_directory_scope)
      get_filename_component (mcs_thirdparty_source
        "${CMAKE_CURRENT_SOURCE_DIR}/${mcs_thirdparty_package}" ABSOLUTE
      )
      include ("${mcs_thirdparty_source}/CMakeLists.txt")
    else()
      add_subdirectory (
        "${CMAKE_CURRENT_SOURCE_DIR}/${mcs_thirdparty_package}"
        "${CMAKE_CURRENT_BINARY_DIR}/${mcs_thirdparty_package}"
      )
    endif()
  endforeach()
endmacro()
