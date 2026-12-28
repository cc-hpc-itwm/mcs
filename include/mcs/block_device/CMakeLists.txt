# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

mcs_install_sdk_headers (FILES
  Block.hpp
  Buffer.hpp
  Reader.hpp
  Storage.hpp
  Writer.hpp
  block/Count.hpp
  block/ID.hpp
  block/Range.hpp
  block/Size.hpp
  block/detail/Count.ipp
  block/detail/ID.ipp
  block/detail/Range.ipp
  block/detail/Size.ipp
  detail/Block.ipp
  detail/Buffer.ipp
  detail/Reader.ipp
  detail/Storage.ipp
  detail/Writer.ipp
  meta_data/Blocks.hpp
  meta_data/Client.hpp
  meta_data/Commands.hpp
  meta_data/Provider.hpp
  meta_data/command/Add.hpp
  meta_data/command/BlockSize.hpp
  meta_data/command/Blocks.hpp
  meta_data/command/Location.hpp
  meta_data/command/NumberOfBlocks.hpp
  meta_data/command/Remove.hpp
  meta_data/detail/Blocks.ipp
  meta_data/detail/Client.ipp
  meta_data/detail/Provider.ipp
  meta_data/provider/Handler.hpp
  storage/with_range.hpp
)
