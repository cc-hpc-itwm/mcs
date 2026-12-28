// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <mcs/testing/tiered_storage/workflow/graph/Description.hpp>
#include <ranges>
#include <stdexcept>
#include <utility>
#include <vector>

namespace mcs::testing::tiered_storage::workflow::graph
{
  namespace
  {
    struct Builder
    {
      [[nodiscard]] auto stage() -> Identifier
      {
        auto const identifier {Identifier {_graph.stages.size()}};

        _graph.stages.emplace_back
          ( Stage
            { .identifier = identifier
            , .inputs = {}
            , .outputs = {}
            }
          );

        return identifier;
      }

      auto artifact
        ( std::vector<Identifier> producers
        , std::vector<Identifier> consumers
        ) -> void
      {
        auto const identifier {Identifier {_graph.artifacts.size()}};

        _graph.artifacts.emplace_back
          ( Artifact
            { .identifier = identifier
            , .producers = std::move (producers)
            , .consumers = std::move (consumers)
            }
          );

        std::ranges::for_each
          ( _graph.artifacts.back().producers
          , [&] (auto const producer)
            {
              producer.at (_graph.stages).outputs.emplace_back (identifier);
            }
          );

        std::ranges::for_each
          ( _graph.artifacts.back().consumers
          , [&] (auto const consumer)
            {
              consumer.at (_graph.stages).inputs.emplace_back (identifier);
            }
          );
      }

      [[nodiscard]] auto linear_stages
        ( std::size_t count
        ) -> std::vector<Identifier>
      {
        auto stages {std::vector<Identifier>{}};
        stages.reserve (count);

        std::ranges::transform
          ( std::views::iota (0UL, count)
          , std::back_inserter (stages)
          , [this] (auto const)
            {
              return stage();
            }
          );

        std::ranges::for_each
          ( std::views::iota (1UL, stages.size())
          , [&] (auto const index)
            {
              artifact
                ( std::vector<Identifier> {stages[index - 1UL]}
                , std::vector<Identifier> {stages[index]}
                );
            }
          );

        return stages;
      }

      [[nodiscard]] auto finish() && -> Graph
      {
        return std::move (_graph);
      }

    private:
      Graph _graph;
    };
  }

  auto chain::generate (Description description) -> Graph
  {
    if (description.length == 0UL)
    {
      throw std::invalid_argument {"chain length must be positive"};
    }

    auto builder {Builder{}};
    auto const stages {builder.linear_stages (description.length)};
    builder.artifact
      ( std::vector<Identifier> {stages.back()}
      , std::vector<Identifier>{}
      );

    return std::move (builder).finish();
  }

  auto fork_and_join::generate (Description const& description) -> Graph
  {
    if (  description.branch_lengths.empty()
       || std::ranges::any_of
          ( description.branch_lengths
           , [] (auto length) noexcept
            {
              return length == 0;
            }
          )
       )
    {
      throw std::invalid_argument
        { "fork-and-join requires positive branch lengths"
        };
    }

    auto builder {Builder{}};
    auto const prefix {builder.linear_stages (description.prefix_length)};

    auto branch_outputs {std::vector<Identifier>{}};
    branch_outputs.reserve (description.branch_lengths.size());

    std::ranges::for_each
      ( description.branch_lengths
      , [&] (auto const length)
        {
          auto const branch {builder.linear_stages (length)};
          auto const producers
            { prefix.empty()
              ? std::vector<Identifier>{}
              : std::vector<Identifier> {prefix.back()}
            };
          builder.artifact
            ( producers
            , std::vector<Identifier> {branch.front()}
            );

          branch_outputs.emplace_back (branch.back());
        }
      );

    auto const suffix {builder.linear_stages (description.suffix_length)};

    if (suffix.empty())
    {
      std::ranges::for_each
        ( branch_outputs
        , [&] (auto const branch_output)
          {
            builder.artifact
              ( std::vector<Identifier> {branch_output}
              , std::vector<Identifier>{}
              );
          }
        );
    }
    else
    {
      std::ranges::for_each
        ( branch_outputs
        , [&] (auto const branch_output)
          {
            builder.artifact
              ( std::vector<Identifier> {branch_output}
              , std::vector<Identifier> {suffix.front()}
              );
          }
        );

      builder.artifact
        ( std::vector<Identifier> {suffix.back()}
        , std::vector<Identifier>{}
        );
    }

    return std::move (builder).finish();
  }
}
