# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

mcs_install_documentation (core/README.md)

if (MCS_BLOCK_DEVICE)
  mcs_install_documentation (block_device/README.md)
endif()

if (MCS_SHARE_SERVICE)
  mcs_install_documentation (share_service/README.md)
endif()

if (MCS_TIERED_STORAGE)
  mcs_install_documentation (tiered_storage/README.md)
endif()

if (MCS_TRANSPORT_LIBFABRIC)
  mcs_install_documentation (
    core/transport/implementation/libfabric/README.md
  )
endif()

if (MCS_FUSE_STORAGE)
  mcs_install_documentation (fuse_storage/ARCHITECTURE.md)
  mcs_install_documentation (fuse_storage/bin/README.md)
  mcs_install_documentation (fuse_storage/bin/storage/demo/README.md)
endif()

