# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_configure_test_script name output)
  set (generated_script "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/${name}")
  configure_file (
    "${CMAKE_CURRENT_SOURCE_DIR}/${name}.in"
    "${CMAKE_CURRENT_BINARY_DIR}/${name}.configured"
    @ONLY
  )
  file (GENERATE
    OUTPUT "${generated_script}"
    INPUT "${CMAKE_CURRENT_BINARY_DIR}/${name}.configured"
    FILE_PERMISSIONS OWNER_READ OWNER_EXECUTE
  )
  set (${output} "${generated_script}" PARENT_SCOPE)
endfunction()
