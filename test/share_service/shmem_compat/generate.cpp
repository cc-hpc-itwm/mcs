// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <cstdint>
#include <fmt/format.h>
#include <fstream>
#include <functional>
#include <mcs/testing/random/seed.hpp>
#include <mcs/testing/random/value/integral.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/main.hpp>
#include <ranges>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
  [[nodiscard]] auto usage (mcs::util::arguments::View args) -> std::string
  {
    return fmt::format
      ( "Usage: {} <metadata-path> <payload-path>", args.at (0)
      );
  }

  auto help (mcs::util::arguments::View args) -> void
  {
    fmt::print ("{}\n", usage (args));
  }

  auto run (mcs::util::arguments::View args) -> int
  {
    if (args.size() != 3)
    {
      throw std::invalid_argument {usage (args)};
    }

    auto const seed {mcs::testing::random::seed()};
    auto metadata {std::ofstream {args.at (1)}};
    metadata.exceptions (std::ios::badbit | std::ios::failbit);
    metadata << "seed=" << seed << '\n';
    metadata.flush();

    auto const segment_size
      { std::invoke (mcs::testing::random::value<std::uint32_t> {1U, 65'536U})
      };
    metadata << "segment_size=" << segment_size << '\n';
    metadata.flush();

    auto payload {std::vector<std::uint8_t> (segment_size)};
    auto byte {mcs::testing::random::value<unsigned int> {0U, 255U}};
    std::ranges::generate (payload, [&] { return std::invoke (byte); });

    auto output
      { std::ofstream {args.at (2), std::ios::binary | std::ios::trunc}
      };
    output.exceptions (std::ios::badbit | std::ios::failbit);
    output.write
      ( reinterpret_cast<char const*> (payload.data())
      , static_cast<std::streamsize> (payload.size())
      );

    fmt::print
      ( "seed={}\nsegment_size={}\n"
      , seed
      , segment_size
      );

    return 0;
  }
}

auto main (int argc, char const** argv) noexcept -> int
{
  return mcs::util::main (argc, argv, help, run);
}
