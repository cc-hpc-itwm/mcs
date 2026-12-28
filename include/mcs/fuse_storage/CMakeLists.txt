# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

if (MCS_FUSE_STORAGE)
  mcs_install_sdk_headers (FILES
    Content.hpp
    Session.hpp
    State.hpp
    main.hpp
    option.hpp
    content/Data.hpp
    content/select.hpp
    content/detail/select.ipp
    content/implementation/Realloc.hpp
    content/implementation/Storage.hpp
    content/implementation/Vector.hpp
    content/implementation/detail/Realloc.ipp
    content/implementation/detail/Storage.ipp
    content/implementation/detail/Vector.ipp
    content/implementation/storage/Part.hpp
    content/implementation/storage/detail/Part.ipp
    content/implementation/storage/detail/for_each_part.ipp
    content/implementation/storage/for_each_part.hpp
    content/implementation/storage/ioctl/command/Distribution.hpp
    content/result/Resize.hpp
    content/result/Write.hpp
    content/result/resize/Error.hpp
    content/result/resize/Success.hpp
    content/result/write/Error.hpp
    content/result/write/Success.hpp
    detail/Session.ipp
    detail/State.ipp
    detail/main.ipp
    detail/state_change.hpp
    reply.hpp
    state/Access.hpp
    state/DirectoryHandle.hpp
    state/Inode.hpp
    state/operations.hpp
    state/detail/operations.hpp
    state/inode/Common.hpp
    state/inode/Directory.hpp
    state/inode/File.hpp
    state/inode/Kind.hpp
    state/inode/Symlink.hpp
    state/inode/detail/Common.ipp
    state/inode/detail/Directory.ipp
    state/inode/detail/File.ipp
    state/inode/detail/Symlink.ipp
    state/inode/directory/Entry.hpp
    state/inode/directory/detail/Entry.ipp
    state/inode/kind/Directory.hpp
    state/inode/kind/File.hpp
    state/inode/kind/Symlink.hpp
  )
endif()
