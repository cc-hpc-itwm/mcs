// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <cstddef>
#include <filesystem>
#include <mcs/util/Copy.hpp>

namespace mcs::testing::libraries
{
  [[nodiscard]] auto copy_files
    ( std::filesystem::path const& source
    , std::filesystem::path const& destination
    , std::size_t
    ) -> std::size_t;

  auto copy_files
    ( std::filesystem::path const& source
    , std::filesystem::path const& destination
    , std::size_t size
    ) -> std::size_t
  {
    auto const input {util::copy::FileReadLocation {source, 0}};
    auto const output {util::copy::FileWriteLocation {destination, 0}};
    auto const copy {util::Copy{}};
    return copy (input, output, size);
  }
}
