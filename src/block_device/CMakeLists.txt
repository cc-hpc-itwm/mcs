# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_link_libraries (mcs
  PUBLIC fmt
  PUBLIC Threads::Threads
)
target_sources (mcs PRIVATE
  Storage.cpp
  block/Count.cpp
  block/ID.cpp
  block/Range.cpp
  block/Size.cpp
  meta_data/Blocks.cpp
  meta_data/command/Add.cpp
  meta_data/command/Location.cpp
  meta_data/command/Remove.cpp
  meta_data/provider/Handler.cpp
  storage/with_range.cpp
)
