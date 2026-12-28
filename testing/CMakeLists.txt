# Copyright (C) 2022,2024-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_library (mcs_testing STATIC)
target_include_directories (mcs_testing
  PUBLIC "${PROJECT_SOURCE_DIR}/testing/include"
)
target_link_libraries (mcs_testing
  PUBLIC GTest::gmock
  PUBLIC fmt
  PUBLIC mcs
)

add_subdirectory (src)
add_subdirectory (bin)
