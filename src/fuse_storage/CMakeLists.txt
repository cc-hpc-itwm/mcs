# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

if (MCS_FUSE_STORAGE)
  target_link_libraries (mcs
    PUBLIC fmt
    PUBLIC fuse3
    PUBLIC Threads::Threads
  )
  target_sources (mcs PRIVATE
    content/select.cpp
    content/implementation/Realloc.cpp
    reply.cpp
    state/inode/Common.cpp
  )
endif()
