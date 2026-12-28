# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_link_libraries (mcs
  PUBLIC asio
  PUBLIC fmt
)
target_sources (mcs PRIVATE
  Chunk.cpp
  shmem_client.cpp
  tcp_provider.cpp
  command/Create.cpp
  command/Remove.cpp
)
