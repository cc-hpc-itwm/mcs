# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_executable (mcs_tiered_storage_control
  Control.cpp
  src/Options.cpp
  src/FMT/Result.cpp
  src/FMT/Success.cpp
  src/FMT/detail/escape_json.cpp
)
target_include_directories (mcs_tiered_storage_control
  PRIVATE "${PROJECT_SOURCE_DIR}/bin/tiered_storage/control/include"
  PRIVATE "${PROJECT_SOURCE_DIR}/src/tiered_storage/include"
)
target_link_libraries (mcs_tiered_storage_control
  PRIVATE fmt
  PRIVATE mcs
  PRIVATE mcs_tiered_storage_bin
)
mcs_install_executable (mcs_tiered_storage_control)
