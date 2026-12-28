# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${PROJECT_SOURCE_DIR}/test/cmake/ConfigureTestScript.cmake")

set (TESTING_BASH_DIRECTORY "${PROJECT_SOURCE_DIR}/testing/bash")

foreach (name IN ITEMS
    blocks block_size cat meta_data_provider number_of_blocks
    remove storage_provider write
)
  string (TOUPPER "${name}" upper)
  set (MCS_TEST_BLOCK_DEVICE_BIN_${upper}
    "$<TARGET_FILE:mcs_block_device_${name}>"
  )
endforeach()

mcs_configure_test_script (test.sh block_device_test_script)

add_test (
  NAME mcs_block_device_bin_test
  COMMAND "${block_device_test_script}"
)
