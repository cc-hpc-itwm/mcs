# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_install_executable_to target destination)
  if (NOT ARGC EQUAL 2)
    message (FATAL_ERROR
      "mcs_install_executable_to requires an executable and destination"
    )
  endif()

  get_target_property (kind "${target}" TYPE)
  if (NOT kind STREQUAL "EXECUTABLE")
    message (FATAL_ERROR
      "mcs_install_executable_to only installs executables: "
      "${target} (${kind})"
    )
  endif()

  install (TARGETS ${target}
    RUNTIME DESTINATION "${destination}"
  )

  mcs_record_install_file ("${destination}/$<TARGET_FILE_NAME:${target}>")

  set_target_properties (${target} PROPERTIES
    INSTALL_RPATH_USE_LINK_PATH TRUE
  )
endfunction()

function (mcs_install_executable target)
  if (NOT ARGC EQUAL 1)
    message (FATAL_ERROR
      "mcs_install_executable requires exactly one executable"
    )
  endif()

  mcs_install_executable_to ("${target}" "${CMAKE_INSTALL_BINDIR}")
endfunction()

function (mcs_install_diagnostic_executable target)
  if (NOT ARGC EQUAL 1)
    message (FATAL_ERROR
      "mcs_install_diagnostic_executable requires exactly one executable"
    )
  endif()

  mcs_install_executable_to ("${target}"
    "${CMAKE_INSTALL_LIBEXECDIR}/mcs/diagnostics"
  )
endfunction()
