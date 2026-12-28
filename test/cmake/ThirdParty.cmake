# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

cmake_minimum_required (VERSION 3.28)

include ("${SOURCE_DIR}/test/install/TemporaryDirectory.cmake")
make_temporary_directory (workspace "${BINARY_ROOT}/third-party")
set (header
  "# Copyright (C) 2026 Fraunhofer ITWM\n"
  "# License: "
  "https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE\n"
)
list (JOIN header "" header)

function (check_graph name definitions expected_order expected_error)
  set (source "${workspace}/${name}/source")
  set (build "${workspace}/${name}/build")
  file (WRITE "${source}/CMakeLists.txt"
    "${header}\n"
    "cmake_minimum_required (VERSION 3.28)\n"
    "project (third_party_fixture LANGUAGES NONE)\n"
    "add_subdirectory (packages)\n"
  )
  file (WRITE "${source}/packages/CMakeLists.txt"
    "${header}\n"
    "include (\"${SOURCE_DIR}/cmake/ThirdParty.cmake\")\n"
    "${definitions}\n"
    "mcs_load_3rdparty()\n"
  )
  foreach (package IN ITEMS a b c d consumer disabled discovery unused)
    file (WRITE "${source}/packages/${package}/CMakeLists.txt"
      "${header}\n"
      "file (APPEND \"${build}/order.txt\" \"${package};\")\n"
    )
  endforeach()
  file (APPEND "${source}/packages/d/CMakeLists.txt"
    "set (MCS_FIXTURE_OUTPUT available PARENT_SCOPE)\n"
  )
  file (APPEND "${source}/packages/a/CMakeLists.txt"
    "if (NOT MCS_FIXTURE_OUTPUT STREQUAL \"available\")\n"
    "  message (FATAL_ERROR \"Dependency output lost its directory scope\")\n"
    "endif()\n"
  )
  file (APPEND "${source}/packages/discovery/CMakeLists.txt"
    "set (MCS_DISCOVERY_OUTPUT available)\n"
  )
  file (APPEND "${source}/packages/consumer/CMakeLists.txt"
    "if (NOT MCS_DISCOVERY_OUTPUT STREQUAL \"available\")\n"
    "  message (FATAL_ERROR \"Discovery variables are not inherited\")\n"
    "endif()\n"
  )

  execute_process (
    COMMAND "${CMAKE_COMMAND}" -S "${source}" -B "${build}"
    RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error
  )
  if (expected_error)
    string (FIND "${output}${error}" "${expected_error}" position)
    if (result STREQUAL "0" OR position EQUAL -1)
      message (FATAL_ERROR
        "${name}: expected '${expected_error}', got ${result}\n"
        "${output}\n${error}"
      )
    endif()
  else()
    if (NOT result STREQUAL "0")
      message (FATAL_ERROR "${name}: ${result}\n${output}\n${error}")
    endif()
    set (actual_order "")
    if (EXISTS "${build}/order.txt")
      file (READ "${build}/order.txt" actual_order)
    endif()
    if (NOT actual_order STREQUAL expected_order)
      message (FATAL_ERROR
        "${name}: expected order '${expected_order}', got '${actual_order}'"
      )
    endif()
  endif()
endfunction()

check_graph (ordered
  "set (enabled ON)
set (disabled OFF)
mcs_add_3rdparty (a WHEN \${enabled} REQUIRES b c)
mcs_add_3rdparty (b DEPENDENCY_ONLY REQUIRES d)
mcs_add_3rdparty (c DEPENDENCY_ONLY REQUIRES d)
mcs_add_3rdparty (d DEPENDENCY_ONLY)
mcs_add_3rdparty (disabled WHEN \${disabled} REQUIRES unused)
mcs_add_3rdparty (unused DEPENDENCY_ONLY)"
  "d;b;c;a;" ""
)
check_graph (disabled
  "set (enabled OFF)
mcs_add_3rdparty (disabled WHEN \${enabled} REQUIRES unused)
mcs_add_3rdparty (unused DEPENDENCY_ONLY)"
  "" ""
)
check_graph (directory_scope
  "mcs_add_3rdparty (consumer WHEN TRUE REQUIRES discovery)
mcs_add_3rdparty (discovery
  DEPENDENCY_ONLY
  DIRECTORY_SCOPE
)"
  "discovery;consumer;" ""
)
check_graph (cycle
  "mcs_add_3rdparty (a WHEN TRUE REQUIRES b)
mcs_add_3rdparty (b WHEN TRUE REQUIRES a)"
  "" "Third-party dependency cycle: a;b;a"
)
check_graph (unknown
  "mcs_add_3rdparty (a WHEN TRUE REQUIRES missing)"
  "" "Unknown third-party dependency: missing"
)
check_graph (duplicate
  "mcs_add_3rdparty (a WHEN TRUE)
mcs_add_3rdparty (a WHEN TRUE)"
  "" "Duplicate third-party definition: a"
)
check_graph (when_true
  "mcs_add_3rdparty (b WHEN TRUE)"
  "b;" ""
)
check_graph (when_false
  "mcs_add_3rdparty (b WHEN FALSE)"
  "" ""
)
check_graph (when_any_true
  "mcs_add_3rdparty (b WHEN_ANY off YeS 0 REQUIRES d)
mcs_add_3rdparty (d DEPENDENCY_ONLY)"
  "d;b;" ""
)
check_graph (when_any_false
  "mcs_add_3rdparty (b WHEN_ANY FALSE 0 REQUIRES unused)
mcs_add_3rdparty (unused DEPENDENCY_ONLY)"
  "" ""
)
check_graph (when_any_invalid_after_true
  "mcs_add_3rdparty (b WHEN_ANY ON MAYBE)"
  "" "WHEN_ANY must be a boolean, got 'MAYBE'"
)
check_graph (when_any_and_when
  "mcs_add_3rdparty (b WHEN FALSE WHEN_ANY TRUE)"
  "" "WHEN and WHEN_ANY cannot be combined"
)
check_graph (when_any_and_dependency_only
  "mcs_add_3rdparty (b DEPENDENCY_ONLY WHEN_ANY FALSE)"
  "" "DEPENDENCY_ONLY cannot be combined with WHEN_ANY"
)
check_graph (empty_when_any
  "mcs_add_3rdparty (b WHEN_ANY)"
  "" "Invalid third-party definition"
)
check_graph (blank_when_any
  "mcs_add_3rdparty (b WHEN_ANY \"\")"
  "" "WHEN_ANY requires at least one boolean"
)

function (check_expression name first second expression expected_order)
  check_graph ("expression-${name}"
    "set (first ${first})
set (second ${second})
set (enabled FALSE)
if (${expression})
  set (enabled TRUE)
endif()
mcs_add_3rdparty (b WHEN \${enabled})"
    "${expected_order}" ""
  )
endfunction()

check_expression (and_true ON ON "first AND second" "b;")
check_expression (and_false ON OFF "first AND second" "")
check_expression (or_true OFF ON "first OR second" "b;")
check_expression (not_true OFF OFF "NOT first" "b;")

check_graph (unknown_boolean
  "mcs_add_3rdparty (b WHEN enabled)"
  "" "WHEN must be a boolean"
)
check_graph (invalid_boolean
  "mcs_add_3rdparty (b WHEN MAYBE)"
  "" "WHEN must be a boolean"
)
check_graph (dependency_only_with_when
  "mcs_add_3rdparty (b DEPENDENCY_ONLY WHEN TRUE)"
  "" "DEPENDENCY_ONLY cannot be combined with WHEN"
)
check_graph (disabled_required
  "mcs_add_3rdparty (b WHEN FALSE)
mcs_add_3rdparty (d WHEN TRUE REQUIRES b)"
  "b;d;" ""
)
check_graph (missing_selection
  "mcs_add_3rdparty (b)"
  "" "selection requires"
)
check_graph (missing_selection_with_requires
  "mcs_add_3rdparty (b REQUIRES c)"
  "" "selection requires"
)
check_graph (empty_when
  "mcs_add_3rdparty (b WHEN)"
  "" "Invalid third-party definition"
)
check_graph (empty_requires
  "mcs_add_3rdparty (b WHEN TRUE REQUIRES)"
  "" "Invalid third-party definition"
)

file (REMOVE_RECURSE "${workspace}")
