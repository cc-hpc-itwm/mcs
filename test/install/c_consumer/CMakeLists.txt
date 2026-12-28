# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

cmake_minimum_required (VERSION 3.28)
project (mcs_c_consumer LANGUAGES C)

find_package (mcs CONFIG REQUIRED)
add_library (consumer OBJECT c_api.c)
target_link_libraries (consumer PRIVATE mcs::mcs)

add_library (storage_plugin SHARED c_api.c)
target_link_libraries (storage_plugin PRIVATE mcs::config)
