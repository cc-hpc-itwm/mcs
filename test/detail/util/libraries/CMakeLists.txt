# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

foreach (utility IN ITEMS
  character
  exception_handling
  filesystem
  filesystem_Copy
  ranges
)
  add_library (mcs_test_util_library_${utility} SHARED ${utility}.cpp)
  target_link_libraries (mcs_test_util_library_${utility}
    PRIVATE mcs
  )
  target_link_options (mcs_test_util_library_${utility}
    PRIVATE "LINKER:--no-undefined"
  )
endforeach()
