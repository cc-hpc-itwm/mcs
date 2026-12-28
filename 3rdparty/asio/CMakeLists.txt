# Copyright (C) 2022-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include (FetchContent)

string (REPLACE "." "-" MCS_ASIO_GIT_VERSION
  "${MCS_ASIO_VERSION}"
)

FetchContent_Declare (asio
  GIT_REPOSITORY  https://github.com/chriskohlhoff/asio.git
  GIT_TAG         asio-${MCS_ASIO_GIT_VERSION}
  GIT_SHALLOW     TRUE
  SOURCE_DIR      ${CMAKE_BINARY_DIR}/3rdparty/asio
  OVERRIDE_FIND_PACKAGE
)
FetchContent_MakeAvailable (asio)

add_library (asio INTERFACE)
target_include_directories (asio
  SYSTEM INTERFACE
    "$<BUILD_INTERFACE:${asio_SOURCE_DIR}/asio/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
)
target_link_libraries (asio INTERFACE Threads::Threads)
target_compile_definitions (asio INTERFACE ASIO_STANDALONE)

mcs_sdk_pc_metadata (CFLAGS -DASIO_STANDALONE)
mcs_install_3rdparty_library (asio)

if (MCS_INSTALL_SDK)
  install (DIRECTORY "${asio_SOURCE_DIR}/asio/include/asio"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  )
  install (FILES "${asio_SOURCE_DIR}/asio/include/asio.hpp"
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  )
endif()
mcs_install_license (asio)
