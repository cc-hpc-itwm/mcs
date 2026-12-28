# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_sources (mcs_testing
  PRIVATE operator==/storage/implementation/Files/Prefix.cpp
  PRIVATE operator==/storage/implementation/SHMEM/Prefix.cpp
  PRIVATE operator==/storage/implementation/Virtual/Parameter/Create.cpp
  PRIVATE printer/memory/Offset.cpp
  PRIVATE printer/memory/Range.cpp
  PRIVATE printer/memory/Size.cpp
  PRIVATE printer/storage/MaxSize.cpp
  PRIVATE printer/storage/implementation/Files/Parameter/Create.cpp
  PRIVATE printer/storage/implementation/Files/Prefix.cpp
  PRIVATE printer/storage/implementation/Heap/Parameter/Create.cpp
  PRIVATE printer/storage/implementation/SHMEM/Parameter/Create.cpp
  PRIVATE printer/storage/implementation/SHMEM/Prefix.cpp
  PRIVATE random/memory/Offset.cpp
  PRIVATE random/memory/Range.cpp
  PRIVATE random/memory/Size.cpp
  PRIVATE random/storage/MaxSize.cpp
  PRIVATE random/storage/implementation/Files/Parameter/Create.cpp
  PRIVATE random/storage/implementation/Files/Prefix.cpp
  PRIVATE random/storage/implementation/Heap/Parameter/Create.cpp
  PRIVATE random/storage/implementation/SHMEM/Parameter/Create.cpp
  PRIVATE random/storage/implementation/SHMEM/Prefix.cpp
  PRIVATE random/storage/implementation/Virtual/Parameter/Create.cpp
  PRIVATE storage/implementation/Files.cpp
  PRIVATE storage/implementation/Heap.cpp
  PRIVATE storage/implementation/SHMEM.cpp
  PRIVATE storage/implementation/Virtual.cpp
)

add_subdirectory (storage/implementation/implement_C_API)

foreach (implementation IN ITEMS Files Heap SHMEM)
  string (TOUPPER "${implementation}" upper)
  set (plugin "mcs_testing_core_storage_implement_c_api_${implementation}")
  set_property (SOURCE
    "${CMAKE_CURRENT_SOURCE_DIR}/storage/implementation/Virtual.cpp"
    TARGET_DIRECTORY mcs_testing
    APPEND PROPERTY COMPILE_DEFINITIONS
    "TESTING_MCS_CORE_STORAGE_IMPLEMENT_C_API_${upper}=\"$<TARGET_FILE:${plugin}>\""
  )
  add_dependencies (mcs_testing "${plugin}")
endforeach()
