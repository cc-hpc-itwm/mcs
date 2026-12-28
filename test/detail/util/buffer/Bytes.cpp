// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <cstddef>
#include <gtest/gtest.h>
#include <mcs/util/buffer/Bytes.hpp>

TEST (UtilBufferBytes, allocates_writable_storage)
{
  auto const buffer {mcs::util::buffer::Bytes {3}};
  auto const bytes {buffer.data<std::byte>()};

  ASSERT_EQ (bytes.size(), 3U);
  bytes[0] = std::byte {0x12};
  bytes[2] = std::byte {0x34};
  EXPECT_EQ (buffer.data<std::byte const>()[0], std::byte {0x12});
  EXPECT_EQ (buffer.data<std::byte const>()[2], std::byte {0x34});
}
