# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

mcs_install_sdk_headers (FILES
  Concepts.hpp
  IArchive.hpp
  Implementation.hpp
  OArchive.hpp
  load.hpp
  load_from.hpp
  save.hpp
  STD/list.hpp
  STD/optional.hpp
  STD/string.hpp
  STD/tuple.hpp
  STD/variant.hpp
  STD/vector.hpp
  STD/detail/list.ipp
  STD/detail/optional.ipp
  STD/detail/string.ipp
  STD/detail/tuple.ipp
  STD/detail/variant.ipp
  STD/detail/vector.ipp
  STD/filesystem/path.hpp
  UTIL/string.hpp
  detail/IArchive.ipp
  detail/OArchive.ipp
  detail/Tag.hpp
  detail/load.ipp
  detail/load_from.ipp
  detail/save.ipp
  detail/tag/STD/List.hpp
  detail/tag/STD/Map.hpp
  detail/tag/STD/Optional.hpp
  detail/tag/STD/Set.hpp
  detail/tag/STD/String.hpp
  detail/tag/STD/UnorderedMap.hpp
  detail/tag/STD/UnorderedSet.hpp
  detail/tag/STD/Variant.hpp
  detail/tag/STD/Vector.hpp
  error/AdditionalBytes.hpp
  error/Load.hpp
  error/NotEnoughBytes.hpp
  error/Save.hpp
  error/WrongTag.hpp
  error/detail/NotEnoughBytes.ipp
)
