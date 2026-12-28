# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_test_tiered_storage name)
  add_executable (mcs_test_tiered_storage_${name} ${name}.cpp)
  target_link_libraries (mcs_test_tiered_storage_${name}
    PRIVATE GTest::gtest_main
    PRIVATE mcs_testing
    ${ARGN}
  )
  gtest_discover_tests (mcs_test_tiered_storage_${name})
endfunction()

mcs_test_tiered_storage (ArtifactText
  PRIVATE fmt
)
target_include_directories (mcs_test_tiered_storage_ArtifactText
  PRIVATE ${PROJECT_SOURCE_DIR}/src/tiered_storage
)
mcs_test_tiered_storage (ArtifactValue
  PRIVATE fmt
)
target_include_directories (mcs_test_tiered_storage_ArtifactValue
  PRIVATE ${PROJECT_SOURCE_DIR}/src/tiered_storage
)
mcs_test_tiered_storage (Batch)
mcs_test_tiered_storage (Configuration
  PRIVATE mcs_tiered_storage_provider
)
target_include_directories (mcs_test_tiered_storage_Configuration
  PRIVATE ${PROJECT_SOURCE_DIR}/src/tiered_storage/include
)
mcs_test_tiered_storage (Path)
mcs_test_tiered_storage (Service
  PRIVATE fmt
)
target_link_options (mcs_test_tiered_storage_Service
  PRIVATE "LINKER:--wrap=fchmod"
  PRIVATE "LINKER:--wrap=ftruncate"
  PRIVATE "LINKER:--wrap=linkat"
  PRIVATE "LINKER:--wrap=openat"
  PRIVATE "LINKER:--wrap=read"
  PRIVATE "LINKER:--wrap=unlinkat"
  PRIVATE "LINKER:--wrap=_ZN3mcs4util7syscall9renameat2EiPKciS3_j"
)
mcs_test_tiered_storage (Workflow
  PRIVATE fmt
)
mcs_test_tiered_storage (Output
  PRIVATE fmt
)
target_include_directories (mcs_test_tiered_storage_Output
  PRIVATE ${PROJECT_SOURCE_DIR}/src/tiered_storage
)
mcs_test_tiered_storage (Control
  PRIVATE fmt
)
mcs_test_tiered_storage (Command
  PRIVATE fmt
)
set (control_test_binary
  "$<TARGET_FILE:mcs_tiered_storage_control>"
)
set (control_test_definition
  "MCS_TEST_TIERED_STORAGE_CONTROL=\"${control_test_binary}\""
)
target_compile_definitions (mcs_test_tiered_storage_Command
  PRIVATE "${control_test_definition}"
)
add_dependencies (mcs_test_tiered_storage_Command
  mcs_tiered_storage_control
)
set (control_source_directory
  "${PROJECT_SOURCE_DIR}/bin/tiered_storage/control"
)
foreach (name IN ITEMS Command Output)
  target_include_directories (mcs_test_tiered_storage_${name}
    PRIVATE "${control_source_directory}/include"
    PRIVATE "${PROJECT_SOURCE_DIR}/src/tiered_storage/include"
  )
  target_link_libraries (mcs_test_tiered_storage_${name}
    PRIVATE mcs_tiered_storage_bin
  )
  target_sources (mcs_test_tiered_storage_${name} PRIVATE
    "${control_source_directory}/src/Options.cpp"
    "${control_source_directory}/src/FMT/detail/escape_json.cpp"
  )
endforeach()
target_sources (mcs_test_tiered_storage_Output PRIVATE
  "${control_source_directory}/src/FMT/Result.cpp"
  "${control_source_directory}/src/FMT/Success.cpp"
)

add_test (
  NAME TieredStorageControl.help
  COMMAND bash
    "${CMAKE_CURRENT_SOURCE_DIR}/ControlHelp.sh"
    "$<TARGET_FILE:mcs_tiered_storage_control>"
)

add_test (
  NAME TieredStorageDirectory.daemon
  COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/DirectoryDaemon.sh"
    "$<TARGET_FILE:mcs_tiered_storage_provider_directory>"
    "$<TARGET_FILE:mcs_tiered_storage_control>"
)
set_tests_properties (TieredStorageDirectory.daemon PROPERTIES TIMEOUT 60)

if (TARGET mcs_tiered_storage_provider_fuse)
  file (REAL_PATH "${CMAKE_BINARY_DIR}" WORKFLOW_BUILD_DIRECTORY)
  string (SHA256 WORKFLOW_BUILD_ID "${WORKFLOW_BUILD_DIRECTORY}")
  string (SUBSTRING "${WORKFLOW_BUILD_ID}" 0 32 WORKFLOW_BUILD_ID)
  set (WORKFLOW_ROOT "/tmp/MCSWorkflow-${WORKFLOW_BUILD_ID}")
  configure_file (
    "${CMAKE_CURRENT_SOURCE_DIR}/CleanupWorkflow.sh.in"
    "${CMAKE_CURRENT_BINARY_DIR}/CleanupWorkflow.sh"
    @ONLY
    FILE_PERMISSIONS OWNER_READ OWNER_EXECUTE
  )

  add_test (
    NAME TieredStorageWorkflowEndToEnd.cleanup
    COMMAND "${CMAKE_CURRENT_BINARY_DIR}/CleanupWorkflow.sh"
      "$<TARGET_FILE:mcs_tiered_storage_provider_fuse>"
  )
  set_tests_properties (
    TieredStorageWorkflowEndToEnd.cleanup
    PROPERTIES
      LABELS "MCSFuse"
      FIXTURES_CLEANUP TieredStorageWorkflowEndToEnd
    )

  file (GENERATE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/FilesystemHelp.sh"
    INPUT "${CMAKE_CURRENT_SOURCE_DIR}/FilesystemHelp.sh.in"
    FILE_PERMISSIONS OWNER_READ OWNER_EXECUTE
  )
  add_test (
    NAME TieredStorageFilesystem.help
    COMMAND "${CMAKE_CURRENT_BINARY_DIR}/FilesystemHelp.sh"
      "$<TARGET_FILE:mcs_tiered_storage_provider_fuse>"
  )
  set_tests_properties (
    TieredStorageFilesystem.help
    PROPERTIES
      LABELS "MCSFuse"
  )

  file (GENERATE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/FilesystemDaemon.sh"
    INPUT "${CMAKE_CURRENT_SOURCE_DIR}/FilesystemDaemon.sh.in"
    FILE_PERMISSIONS OWNER_READ OWNER_EXECUTE
  )
  add_test (
    NAME TieredStorageFilesystem.daemon
    COMMAND "${CMAKE_CURRENT_BINARY_DIR}/FilesystemDaemon.sh"
      "$<TARGET_FILE:mcs_tiered_storage_provider_fuse>"
      "$<TARGET_FILE:mcs_tiered_storage_control>"
  )
  set_tests_properties (
    TieredStorageFilesystem.daemon
    PROPERTIES
      LABELS "MCSFuse"
      TIMEOUT 45
  )

  function (mcs_test_tiered_storage_workflow name scenario content)
    add_test (NAME TieredStorageWorkflowEndToEnd.${name}
      COMMAND ${CMAKE_COMMAND}
        -DSCENARIO=${scenario}
        -DCONTENT=${content}
        -DRUNNER=$<TARGET_FILE:mcs_testing_tiered_storage_workflow_runner>
        -DFILESYSTEM=$<TARGET_FILE:mcs_tiered_storage_provider_fuse>
        -DCONTROL=$<TARGET_FILE:mcs_tiered_storage_control>
        -DBACKING=${CMAKE_CURRENT_BINARY_DIR}/workflow-${name}-backing
        -DWORKFLOW_ROOT=${WORKFLOW_ROOT}
        -DWORKFLOW_NAME=${name}
        -P ${CMAKE_CURRENT_SOURCE_DIR}/RunWorkflow.cmake
      )
  endfunction()

  mcs_test_tiered_storage_workflow (Vector chain Vector)
  mcs_test_tiered_storage_workflow (Realloc chain Realloc)
  mcs_test_tiered_storage_workflow (StorageFiles chain StorageFiles)
  mcs_test_tiered_storage_workflow (StorageHeap chain StorageHeap)
  mcs_test_tiered_storage_workflow (StorageSHMEM chain StorageSHMEM)
  mcs_test_tiered_storage_workflow (StorageVirtual chain StorageVirtual)
  mcs_test_tiered_storage_workflow (fork_and_join fork-and-join StorageHeap)
  mcs_test_tiered_storage_workflow (control_failure
    control-failure
    StorageHeap
  )
  set_tests_properties (
    TieredStorageWorkflowEndToEnd.Vector
    TieredStorageWorkflowEndToEnd.Realloc
    TieredStorageWorkflowEndToEnd.StorageFiles
    TieredStorageWorkflowEndToEnd.StorageHeap
    TieredStorageWorkflowEndToEnd.StorageSHMEM
    TieredStorageWorkflowEndToEnd.StorageVirtual
    TieredStorageWorkflowEndToEnd.fork_and_join
    TieredStorageWorkflowEndToEnd.control_failure
    PROPERTIES
      LABELS "MCSFuse"
      FIXTURES_REQUIRED TieredStorageWorkflowEndToEnd
      TIMEOUT 60
  )
  set_tests_properties (
    TieredStorageWorkflowEndToEnd.control_failure
    PROPERTIES TIMEOUT 15
  )
endif()
