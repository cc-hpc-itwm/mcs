# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

add_custom_target (mcs_install_test_dependencies)
if (NOT MCS_INSTALL_RUNTIME AND NOT MCS_INSTALL_SDK)
  return()
endif()
foreach (directory IN ITEMS
    BINDIR LIBDIR LIBEXECDIR INCLUDEDIR DOCDIR DATADIR
)
  set (destination "${CMAKE_INSTALL_${directory}}")
  cmake_path (NORMAL_PATH destination)
  if (  IS_ABSOLUTE "${destination}"
     OR destination MATCHES "^\\.\\.(/|$)"
     )
    message (FATAL_ERROR
      "CMAKE_INSTALL_${directory}='${CMAKE_INSTALL_${directory}}' "
      "normalizes to '${destination}'. Installation tests require relative "
      "destinations within the installation prefix. "
      "Use a contained relative destination or configure with -DMCS_TEST=OFF."
    )
  endif()
endforeach()
get_property (MCS_FUSE_BUNDLED GLOBAL PROPERTY MCS_FUSE_BUNDLED)

foreach (inventory IN ITEMS Common Runtime SDK)
  configure_file (inventory/${inventory}.cmake.in
    inventory/${inventory}.cmake @ONLY
  )
endforeach()
configure_file (CheckInventory.cmake.in CheckInventory.cmake @ONLY)

if (MCS_INSTALL_SDK)
  find_program (MCS_TEST_PKG_CONFIG NAMES pkg-config pkgconf REQUIRED)
  add_library (mcs_install_test_c_api OBJECT c_consumer/c_api.c)
  target_link_libraries (mcs_install_test_c_api
    PRIVATE mcs
  )
  add_dependencies (mcs_install_test_dependencies
    mcs fmt fmt-c mcs_install_test_c_api
  )
  configure_file (RunConsumer.cmake.in RunConsumer.cmake @ONLY)
  add_test (NAME MCSInstall.consumer
    COMMAND ${CMAKE_COMMAND} "-DCONFIGURATION=$<CONFIG>"
      -P "${CMAKE_CURRENT_BINARY_DIR}/RunConsumer.cmake"
  )
  set_tests_properties (MCSInstall.consumer PROPERTIES
    LABELS "installation"
    TIMEOUT 180
  )
endif()

if (MCS_INSTALL_RUNTIME)
  set (executables "")
  set (diagnostic_executables
    mcs_transport_asio_client
    mcs_transport_asio_provider
    mcs_rpc_ping_client
    mcs_rpc_ping_provider
  )
  if (MCS_BLOCK_DEVICE)
    list (APPEND executables
      mcs_block_device_block_size
      mcs_block_device_blocks
      mcs_block_device_cat
      mcs_block_device_meta_data_provider
      mcs_block_device_number_of_blocks
      mcs_block_device_remove
      mcs_block_device_storage_provider
      mcs_block_device_write
    )
  endif()
  if (MCS_SHARE_SERVICE)
    list (APPEND executables
      mcs_share_service_cat
      mcs_share_service_create
      mcs_share_service_provider
      mcs_share_service_remove
      mcs_share_service_tcp_provider
      mcs_share_service_write
    )
  endif()
  if (MCS_TIERED_STORAGE)
    list (APPEND executables
      mcs_tiered_storage_control
      mcs_tiered_storage_provider_directory
    )
  endif()
  if (MCS_TRANSPORT_LIBFABRIC)
    list (APPEND diagnostic_executables
      mcs_transport_libfabric_client
      mcs_transport_libfabric_provider
    )
  endif()
  if (MCS_FUSE_STORAGE)
    list (APPEND executables
      mcs_fuse_fs
      mcs_fuse_storage_fs_distribution
    )
    if (MCS_TIERED_STORAGE_PROVIDER_FUSE)
      list (APPEND executables mcs_tiered_storage_provider_fuse)
    endif()
  endif()
  set (MCS_RUNTIME_EXECUTABLES "")
  foreach (target IN LISTS executables)
    list (APPEND MCS_RUNTIME_EXECUTABLES
      "${CMAKE_INSTALL_BINDIR}/$<TARGET_FILE_NAME:${target}>"
    )
  endforeach()
  foreach (target IN LISTS diagnostic_executables)
    list (APPEND MCS_RUNTIME_EXECUTABLES
      "${CMAKE_INSTALL_LIBEXECDIR}/mcs/diagnostics/$<TARGET_FILE_NAME:${target}>"
    )
  endforeach()
  set (MCS_RUNTIME_LIBRARIES "")
  add_custom_target (mcs_install_test_runtime_dependencies)
  add_dependencies (mcs_install_test_runtime_dependencies
    ${executables}
    ${diagnostic_executables}
  )
  add_dependencies (mcs_install_test_dependencies
    mcs_install_test_runtime_dependencies
  )
  configure_file (RunRuntime.cmake.in RunRuntime.cmake.in @ONLY)
  file (GENERATE
    OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/RunRuntime.cmake"
    INPUT "${CMAKE_CURRENT_BINARY_DIR}/RunRuntime.cmake.in"
  )
  add_test (NAME MCSInstall.runtime
    COMMAND ${CMAKE_COMMAND} "-DCONFIGURATION=$<CONFIG>"
      -P "${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/RunRuntime.cmake"
  )
  set_tests_properties (MCSInstall.runtime PROPERTIES
    LABELS "installation"
    TIMEOUT 180
  )
endif()
