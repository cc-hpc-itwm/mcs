// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <filesystem>
#include <mcs/util/AbsolutePath.hpp>
#include <mcs/util/NonExistingPath.hpp>
#include <mcs/util/OpenFile.hpp>
#include <mcs/util/TemporaryDirectory.hpp>
#include <mcs/util/TemporaryFile.hpp>
#include <mcs/util/fopen.hpp>
#include <mcs/util/read_file.hpp>
#include <mcs/util/touch.hpp>
#include <string>

namespace mcs::testing::libraries
{
  [[nodiscard]] auto temporary_content (std::filesystem::path const&)
    -> std::string;

  auto temporary_content (std::filesystem::path const& path) -> std::string
  {
    auto const absolute {util::AbsolutePath {path}};
    auto const file {util::TemporaryFile {absolute.path(), "{}", "content"}};
    return util::read_file (file.path());
  }
}
