# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

function (mcs_add_block_device_executable name)
  add_executable (mcs_block_device_${name}
    ${name}.cpp
  )
  target_link_libraries (mcs_block_device_${name}
    PRIVATE fmt
    PRIVATE mcs
  )

  mcs_install_executable (mcs_block_device_${name})
endfunction()

mcs_add_block_device_executable (block_size)
mcs_add_block_device_executable (blocks)
mcs_add_block_device_executable (cat)
mcs_add_block_device_executable (meta_data_provider)
mcs_add_block_device_executable (number_of_blocks)
mcs_add_block_device_executable (remove)
mcs_add_block_device_executable (storage_provider)
mcs_add_block_device_executable (write)
