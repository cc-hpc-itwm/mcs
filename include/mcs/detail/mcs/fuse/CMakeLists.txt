# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

if (MCS_FUSE_STORAGE)
  mcs_install_sdk_headers (FILES
    detail/managed_not_null_resource.hpp
    detail/managed_object.hpp
    low_level.hpp
    session/Options.hpp
    session/option/Clone_fd.hpp
    session/option/Foreground.hpp
    session/option/MaxThreads.hpp
    session/option/Mountpoint.hpp
    session/option/Singlethread.hpp
  )
endif()
