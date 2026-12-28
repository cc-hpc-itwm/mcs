# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (make_temporary_directory output prefix)
  execute_process (
    COMMAND mktemp -d "${prefix}-XXXXXXXXXXXX"
    RESULT_VARIABLE result
    OUTPUT_VARIABLE directory
    ERROR_VARIABLE error
    OUTPUT_STRIP_TRAILING_WHITESPACE
  )
  if (NOT result STREQUAL "0")
    message (FATAL_ERROR
      "Could not create temporary directory for ${prefix}: ${result}\n${error}"
    )
  endif()
  set (${output} "${directory}" PARENT_SCOPE)
endfunction()
