# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

file (REMOVE_RECURSE "${BACKING}")
file (MAKE_DIRECTORY "${BACKING}")

file (MAKE_DIRECTORY "${WORKFLOW_ROOT}")
set (directory_name "${WORKFLOW_NAME}")

if (CONTENT STREQUAL "StorageFiles")
  # Exercise quote escaping in the Files storage prefix.
  string (APPEND directory_name "\"")
endif()

execute_process (
  COMMAND mktemp -d "${WORKFLOW_ROOT}/${directory_name}.XXXXXX"
  RESULT_VARIABLE directory_result
  OUTPUT_VARIABLE local_base
  ERROR_VARIABLE directory_error
  OUTPUT_STRIP_TRAILING_WHITESPACE
)

if (NOT directory_result STREQUAL "0")
  message (FATAL_ERROR
    "Could not create run directory for ${WORKFLOW_NAME} in ${WORKFLOW_ROOT}"
    " (${directory_result}):\n${directory_error}"
  )
endif()

if (SCENARIO STREQUAL "control-failure")
  find_program (CONTROL_FAILURE_COMMAND false REQUIRED)
  set (CONTROL "${CONTROL_FAILURE_COMMAND}")
endif()

set (arguments
  --filesystem "${FILESYSTEM}"
  --control "${CONTROL}"
  --backing "${BACKING}"
  --local-base "${local_base}"
  --content "${CONTENT}"
  --nodes 3
  --artifact-size 1048576
  --seed 1729
)

if (SCENARIO STREQUAL "chain" OR SCENARIO STREQUAL "control-failure")
  list (APPEND arguments --graph chain --length 6)
elseif (SCENARIO STREQUAL "fork-and-join")
  list (APPEND arguments
    --graph fork-and-join
    --prefix-length 2
    --branch-lengths 2,3,2
    --suffix-length 2
  )
else()
  message (FATAL_ERROR "unknown Workflow scenario ${SCENARIO}")
endif()

execute_process (
  COMMAND "${CMAKE_COMMAND}" -E env "TMPDIR=${local_base}"
    "${RUNNER}" ${arguments}
  RESULT_VARIABLE result
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error
)

if (SCENARIO STREQUAL "control-failure")
  if (NOT result STREQUAL "1" OR NOT error MATCHES "child process failed")
    message (FATAL_ERROR
      "Workflow did not report the expected control failure: ${result}\n"
      "stdout:\n${output}\n"
      "stderr:\n${error}"
    )
  endif()

  if (error MATCHES "sending SIGKILL")
    message (FATAL_ERROR "Filesystem ignored SIGTERM:\n${error}")
  endif()
elseif (NOT result STREQUAL "0")
  message (FATAL_ERROR
    "Workflow ${WORKFLOW_NAME} (${SCENARIO}, ${CONTENT}) failed: ${result}\n"
    "stdout:\n${output}\n"
    "stderr:\n${error}"
  )
endif()
