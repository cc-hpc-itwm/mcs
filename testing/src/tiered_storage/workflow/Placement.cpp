// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <mcs/testing/tiered_storage/workflow/placement/Plan.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <random>
#include <ranges>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <vector>

namespace mcs::testing::tiered_storage::workflow::placement
{
  namespace
  {
    using graph::Identifier;

    struct Components
    {
      [[nodiscard]] explicit Components (std::size_t size)
        : _parent{}
      {
        _parent.reserve (size);

        std::ranges::transform
          ( std::views::iota (0UL, size)
          , std::back_inserter (_parent)
          , [] (auto const value) noexcept
            {
              return Identifier {value};
            }
          );
      }

      [[nodiscard]] auto find (Identifier value) -> Identifier
      {
        if (value.at (_parent) != value)
        {
          value.at (_parent) = find (value.at (_parent));
        }

        return value.at (_parent);
      }

      auto merge (Identifier left, Identifier right) -> void
      {
        left = find (left);
        right = find (right);

        if (left != right)
        {
          right.at (_parent) = left;
        }
      }

    private:
      std::vector<Identifier> _parent;
    };
  }

  auto generate
    ( graph::Graph const& graph
    , std::vector<artifact::Description> const& artifacts
    , std::size_t nodes
    , double same_node_probability
    , std::uint64_t seed
    ) -> Plan
  {
    if (nodes == 0UL)
    {
      throw std::invalid_argument {"node count must be positive"};
    }

    if (  !std::isfinite (same_node_probability)
       || same_node_probability < 0.0
       || same_node_probability > 1.0
       )
    {
      throw std::invalid_argument
        { "same-node probability must be between zero and one"
        };
    }

    if (artifacts.size() != graph.artifacts.size())
    {
      throw std::invalid_argument {"artifact descriptions do not match graph"};
    }

    auto components {Components {graph.stages.size()}};

    std::ranges::for_each
      ( graph.artifacts
      , [&] (auto const& graph_artifact)
        {
          if (  graph_artifact.identifier.at (artifacts).persistence.visit
                ( [] (auto const& value) noexcept
                  {
                    return std::is_same_v
                      < std::decay_t<decltype (value)>
                      , mcs::tiered_storage::artifact::persistence::Temporary
                      >;
                  }
                )
             && !graph_artifact.producers.empty()
             )
          {
            auto const producer {graph_artifact.producers.front()};

            std::ranges::for_each
              ( graph_artifact.consumers
              , [&] (auto const consumer)
                {
                  components.merge (producer, consumer);
                }
              );
          }
        }
      );

    auto generator {std::mt19937_64 {seed}};
    auto node_distribution
      { std::uniform_int_distribution<std::size_t> {0, nodes - 1}
      };
    auto same_node {std::bernoulli_distribution {same_node_probability}};
    auto const unassigned {nodes};

    auto component_nodes
      { std::vector<std::size_t> (graph.stages.size(), unassigned)
      };

    auto plan
      { Plan
        { .stage_nodes = std::vector<std::size_t>
                         ( graph.stages.size()
                         , unassigned
                         )
        }
      };

    std::ranges::for_each
      ( graph.stages
      , [&] (auto const& stage)
        {
          auto const component {components.find (stage.identifier)};

          if (component.at (component_nodes) == unassigned)
          {
            auto node {std::invoke (node_distribution, generator)};

            std::ignore = std::ranges::find_if
              ( stage.inputs
              , [&] (auto const input_identifier)
                {
                  auto const& input {input_identifier.at (graph.artifacts)};
                  if ( !input.producers.empty()
                     && std::invoke (same_node, generator)
                     )
                  {
                    auto const producer_node
                      { input.producers.front().at (plan.stage_nodes)
                      };

                    if (producer_node != unassigned)
                    {
                      node = producer_node;

                      return true;
                    }
                  }

                  return false;
                }
              );

            component.at (component_nodes) = node;
          }

          stage.identifier.at (plan.stage_nodes)
            = component.at (component_nodes)
            ;
        }
      );

    validate (graph, artifacts, plan, nodes);

    return plan;
  }

  auto validate
    ( graph::Graph const& graph
    , std::vector<artifact::Description> const& artifacts
    , Plan const& plan
    , std::size_t nodes
    ) -> void
  {
    if (plan.stage_nodes.size() != graph.stages.size())
    {
      throw std::invalid_argument
        { "placement stage count does not match graph"
        };
    }

    if ( std::ranges::any_of
         ( plan.stage_nodes
         , [nodes] (auto const node) noexcept
           {
             return node >= nodes;
           }
         )
       )
    {
      throw std::invalid_argument {"placement contains an invalid node"};
    }

    if ( std::ranges::any_of
         ( graph.artifacts
         , [&] (auto const& artifact)
           {
             if ( !artifact.identifier.at (artifacts).persistence.visit
                  ( [] (auto const& value) noexcept
                    {
                      return std::is_same_v
                        < std::decay_t<decltype (value)>
                        , mcs::tiered_storage::artifact::persistence::Temporary
                        >;
                    }
                  )
                || artifact.producers.empty()
                )
             {
               return false;
             }

             auto const node
               { artifact.producers.front().at (plan.stage_nodes)
               };

             return std::ranges::any_of
               ( artifact.consumers
               , [&] (auto const consumer)
                 {
                   return consumer.at (plan.stage_nodes) != node;
                 }
               );
           }
         )
      )
    {
      throw std::invalid_argument
        { "temporary artifact crosses a node boundary"
        };
    }
  }
}
