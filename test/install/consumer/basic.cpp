// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <asio/io_context.hpp>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fmt/format.h>
#include <functional>
#include <mcs/core/storage/ID.hpp>
#include <mcs/util/are_pairwise_disjoint.hpp>

auto main() -> int
{
  auto const identifier {mcs::core::storage::ID{}};
  auto const context {asio::io_context{}};
  auto const actual {std::hash<mcs::core::storage::ID>{} (identifier)};
  auto const expected {std::hash<std::uintmax_t>{} (0U)};
  auto const actual_text {fmt::format ("{}", actual)};
  auto const expected_text {fmt::format ("{}", expected)};
  auto const directory {std::filesystem::current_path()};
  return  actual_text == expected_text && !context.stopped()
       && !mcs::util::are_pairwise_disjoint (directory, directory / "future")
    ? EXIT_SUCCESS
    : EXIT_FAILURE
    ;
}
