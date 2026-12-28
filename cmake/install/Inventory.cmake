# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_record_install_file path)
  set_property (GLOBAL APPEND PROPERTY MCS_INSTALL_INVENTORY_FILES "${path}")
endfunction()

function (mcs_record_install_directory path)
  set_property (GLOBAL APPEND PROPERTY
    MCS_INSTALL_INVENTORY_DIRECTORIES "${path}"
  )
endfunction()

function (mcs_generate_install_inventory output_directory)
  get_property (files GLOBAL PROPERTY MCS_INSTALL_INVENTORY_FILES)
  get_property (directories GLOBAL PROPERTY MCS_INSTALL_INVENTORY_DIRECTORIES)
  list (REMOVE_DUPLICATES files)
  list (REMOVE_DUPLICATES directories)

  set (content "set (install_files\n")
  foreach (path IN LISTS files)
    string (APPEND content "  \"${path}\"\n")
  endforeach()

  string (APPEND content ")\nset (install_directories\n")
  foreach (path IN LISTS directories)
    string (APPEND content "  \"${path}\"\n")
  endforeach()
  string (APPEND content ")\n")

  file (GENERATE
    OUTPUT "${output_directory}/$<CONFIG>/InstallInventory.cmake"
    CONTENT "${content}"
  )
endfunction()
