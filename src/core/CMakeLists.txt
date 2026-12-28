# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_link_libraries (mcs
  PUBLIC asio
  PUBLIC fmt
  PUBLIC Threads::Threads
)
target_sources (mcs PRIVATE
  control/command/file/Read.cpp
  control/command/file/Write.cpp
  control/command/segment/Create.cpp
  control/command/segment/Remove.cpp
  control/command/storage/Remove.cpp
  control/command/storage/Size.cpp
  control/command/storage/size/Max.cpp
  control/command/storage/size/Used.cpp
  memory/Offset.cpp
  memory/Range.cpp
  memory/Size.cpp
  segment/ID.cpp
  storage/ID.cpp
  storage/Implement_C_API.cpp
  storage/MaxSize.cpp
  storage/Parameter.cpp
  storage/implementation/Files.cpp
  storage/implementation/Heap.cpp
  storage/implementation/Import_C_API.cpp
  storage/implementation/SHMEM.cpp
  storage/implementation/Virtual.cpp
  transport/Address.cpp
  transport/implementation/ASIO/command/Get.cpp
  transport/implementation/ASIO/command/Put.cpp
)
if (MCS_TRANSPORT_LIBFABRIC)
  target_link_libraries (mcs PUBLIC libfabric)
  target_sources (mcs PRIVATE
    transport/implementation/libfabric/command/Get.cpp
    transport/implementation/libfabric/command/Put.cpp
    transport/implementation/libfabric/libfabric/Domain.cpp
    transport/implementation/libfabric/libfabric/Name.cpp
    transport/implementation/libfabric/libfabric/Provider.cpp
    transport/implementation/libfabric/libfabric/detail/fi/AddressVector.cpp
    transport/implementation/libfabric/libfabric/detail/fi/CompletionQueue.cpp
    transport/implementation/libfabric/libfabric/detail/fi/Domain.cpp
    transport/implementation/libfabric/libfabric/detail/fi/Endpoint.cpp
    transport/implementation/libfabric/libfabric/detail/fi/Fabric.cpp
    transport/implementation/libfabric/libfabric/detail/fi/Hints.cpp
    transport/implementation/libfabric/libfabric/detail/fi/Info.cpp
    transport/implementation/libfabric/transporter/rdm/Client.cpp
    transport/implementation/libfabric/transporter/rdm/Interface.cpp
    transport/implementation/libfabric/transporter/rdm/Provider.cpp
    transport/implementation/libfabric/error/LibfabricError.cpp
  )
endif()
