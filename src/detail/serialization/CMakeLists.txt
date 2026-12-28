# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_link_libraries (mcs PUBLIC fmt)
target_sources (mcs PRIVATE
  IArchive.cpp
  OArchive.cpp
  STD/filesystem/path.cpp
  UTIL/string.cpp
  error/AdditionalBytes.cpp
  error/Load.cpp
  error/NotEnoughBytes.cpp
  error/Save.cpp
  error/WrongTag.cpp
)
