// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <iterator>
#include <limits>
#include <mcs/testing/tiered_storage/workflow/artifact/Description.hpp>
#include <mcs/util/cast.hpp>
#include <mcs/util/divru.hpp>
#include <mcs/util/fopen.hpp>
#include <mcs/util/syscall/fileno.hpp>
#include <mcs/util/syscall/read_retrying_on_interrupt.hpp>
#include <mcs/util/syscall/write_retrying_on_interrupt.hpp>
#include <random>
#include <ranges>
#include <stdexcept>
#include <vector>

namespace mcs::testing::tiered_storage::workflow::artifact
{
  auto describe
    ( graph::Graph const& graph
    , std::size_t size
    , double persistent_fraction
    , std::uint64_t seed
    ) -> std::vector<Description>
  {
    if (size == 0UL)
    {
      throw std::invalid_argument {"artifact size must be positive"};
    }

    if (  !std::isfinite (persistent_fraction)
       || persistent_fraction < 0.0
       || persistent_fraction > 1.0
       )
    {
      throw std::invalid_argument
        { "persistent artifact fraction must be between zero and one"
        };
    }

    auto identifiers {std::vector<graph::Identifier>{}};
    identifiers.reserve (graph.artifacts.size());

    std::ranges::transform
      ( std::views::iota (0UL, graph.artifacts.size())
      , std::back_inserter (identifiers)
      , [] (auto const value) noexcept
        {
          return graph::Identifier {value};
        }
      );

    auto generator {std::mt19937_64 {seed}};
    std::ranges::shuffle (identifiers, generator);

    auto const persistent_count
      { util::cast<std::size_t>
        ( std::llround
          ( persistent_fraction * static_cast<double> (identifiers.size())
          )
        )
      };

    auto persistent {std::vector<bool> (identifiers.size(), false)};
    auto selected {std::size_t {0}};

    std::ranges::for_each
      ( graph.artifacts
      , [&] (auto const& artifact)
        {
          if (artifact.consumers.empty())
          {
            artifact.identifier.at (persistent) = true;
            ++selected;
          }
        }
      );

    if (selected > persistent_count)
    {
      throw std::invalid_argument
        { "persistent fraction is too small for workflow outputs"
        };
    }

    std::ranges::for_each
      ( identifiers
      , [&] (auto const identifier)
        {
          if (selected < persistent_count && !identifier.at (persistent))
          {
            identifier.at (persistent) = true;

            ++selected;
          }
        }
      );

    auto descriptions {std::vector<Description>{}};
    descriptions.reserve (identifiers.size());

    std::ranges::transform
      ( std::views::iota (0UL, identifiers.size())
      , std::back_inserter (descriptions)
      , [&] (auto const value)
        {
          auto const identifier {graph::Identifier {value}};

          return Description
            { .identifier = identifier
            , .size = size
            , .persistence = identifier.at (persistent)
                ? mcs::tiered_storage::artifact::Persistence
                  { mcs::tiered_storage::artifact::persistence::Persistent{}
                  }
                : mcs::tiered_storage::artifact::Persistence
                  { mcs::tiered_storage::artifact::persistence::Temporary{}
                  }
            };
        }
      );

    return descriptions;
  }

  namespace
  {
    [[nodiscard]] auto byte
      ( Description const& description
      , std::size_t offset
      ) -> char
    {
      auto value
        { util::cast<int>
          ( ( std::hash<graph::Identifier>{} (description.identifier) * 131UL
            + offset * 17UL
          )
          % 251UL
          )
        };

      if ( std::numeric_limits<char>::is_signed
         && value > std::numeric_limits<char>::max()
         )
      {
        value -= util::cast<int> (std::numeric_limits<unsigned char>::max())
               + 1
          ;
      }
      return util::cast<char> (value);
    }
  }

  auto write
    ( std::filesystem::path const& path
    , Description const& description
    , std::size_t block_size
    ) -> void
  {
    if (block_size == 0UL)
    {
      throw std::invalid_argument {"artifact block size must be positive"};
    }

    std::filesystem::create_directories (path.parent_path());

    auto const output {util::fopen (path, "wb")};
    auto const descriptor {util::syscall::fileno (output.get())};

    auto block
      { std::vector<char> (std::min (description.size, block_size))
      };
    auto const block_count {mcs::util::divru (description.size, block_size)};

    std::ranges::for_each
      ( std::views::iota (0UL, block_count)
      , [&] (auto const block_index)
        {
          auto const offset {block_index * block.size()};
          auto const count
            { std::min (block.size(), description.size - offset)
            };

          std::ranges::transform
            ( std::views::iota (0UL, count)
            , std::begin (block)
            , [&] (auto const index)
              {
                return byte (description, offset + index);
              }
            );

          auto written {std::size_t {0}};

          while (written < count)
          {
            auto const transferred
              { util::syscall::write_retrying_on_interrupt
                ( descriptor, block.data() + written, count - written
                )
              };

            if (transferred == 0)
            {
              throw std::runtime_error {"writing generated artifact failed"};
            }

            written += util::cast<std::size_t> (transferred);
          }
        }
      );
  }

  auto validate
    ( std::filesystem::path const& path
    , Description const& description
    , std::size_t block_size
    ) -> void
  {
    if (block_size == 0UL)
    {
      throw std::invalid_argument {"artifact block size must be positive"};
    }

    auto const input {util::fopen (path, "rb")};
    auto const descriptor {util::syscall::fileno (input.get())};

    auto block {std::vector<char> (std::min (description.size, block_size))};
    auto const block_count {mcs::util::divru (description.size, block_size)};

    std::ranges::for_each
      ( std::views::iota (0UL, block_count)
      , [&] (auto const block_index)
        {
          auto const offset {block_index * block.size()};
          auto const count
            { std::min (block.size(), description.size - offset)
            };

          auto consumed {std::size_t {0}};

          while (consumed < count)
          {
            auto const transferred
              { util::syscall::read_retrying_on_interrupt
                ( descriptor, block.data() + consumed, count - consumed
                )
              };

            if (transferred == 0)
            {
              throw std::runtime_error {"artifact is shorter than expected"};
            }

            consumed += util::cast<std::size_t> (transferred);
          }

          if ( std::ranges::any_of
               ( std::views::iota (0UL, count)
               , [&] (auto const index)
                 {
                   return block[index] != byte (description, offset + index);
                 }
               )
             )
          {
            throw std::runtime_error {"artifact content validation failed"};
          }
        }
      );

    auto extra {char{}};
    auto const count
      { util::syscall::read_retrying_on_interrupt (descriptor, &extra, 1)
      };

    if (count != 0)
    {
      throw std::runtime_error {"artifact is longer than expected"};
    }
  }
}
