# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

mcs_install_sdk_headers (FILES
  clang/WORKAROUND_BROKEN_TEMPLATED_DTOR_PARSER.hpp
  gcc/WORKAROUND_BROKEN_TEMPLATE_FORWARD_DECLARATION.hpp
)

if (MCS_TRANSPORT_LIBFABRIC)
  mcs_install_sdk_headers (FILES
    gcc/WORKAROUND_FALSE_WARNING_WITH_DEFAULT_COMPARE.hpp
    gcc/WORKAROUND_FALSE_WARNING_WITH_RANGES_COMPARE.hpp
  )
endif()
