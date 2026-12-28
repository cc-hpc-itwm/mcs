# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

mcs_install_sdk_headers (FILES
  Chunk.hpp
  Client.hpp
  Commands.hpp
  Provider.hpp
  SupportedStorageImplementations.hpp
  shmem_client.hpp
  tcp_provider.h
  command/Attach.hpp
  command/Create.hpp
  command/Remove.hpp
  command/detail/Attach.ipp
  command/detail/Create.ipp
  command/detail/Remove.ipp
  detail/Chunk.ipp
  detail/Client.ipp
  detail/Provider.ipp
  provider/Handler.hpp
  provider/detail/Handler.ipp
)
