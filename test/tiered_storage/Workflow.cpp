// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <cstddef>
#include <fmt/format.h>
#include <functional>
#include <gtest/gtest.h>
#include <limits>
#include <mcs/testing/UniqTemporaryDirectory.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/testing/tiered_storage/workflow/artifact/Description.hpp>
#include <mcs/testing/tiered_storage/workflow/graph/Description.hpp>
#include <mcs/testing/tiered_storage/workflow/graph/Identifier.hpp>
#include <mcs/testing/tiered_storage/workflow/placement/Plan.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/util/syscall/Error.hpp>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>

namespace
{
  TEST (TieredStorageWorkflow, identifier_is_a_bounded_domain_value)
  {
    using mcs::testing::tiered_storage::workflow::graph::Identifier;

    auto const identifier {Identifier {1UL}};
    auto const values {std::array {17, 23}};

    EXPECT_EQ (identifier.at (values), 23);
    EXPECT_EQ (identifier, Identifier {1UL});
    EXPECT_EQ (fmt::format ("{}", identifier), "1");
    EXPECT_EQ
      ( std::hash<Identifier>{} (identifier)
      , std::hash<std::size_t>{} (1UL)
      );
  }

  TEST (TieredStorageWorkflow, generates_chain)
  {
    namespace chain = mcs::testing::tiered_storage::workflow::graph::chain;

    auto const graph {chain::generate (chain::Description {.length = 5UL})};

    ASSERT_EQ (graph.stages.size(), 5UL);
    ASSERT_EQ (graph.artifacts.size(), 5UL);
    EXPECT_TRUE (graph.stages.front().inputs.empty());
    EXPECT_TRUE (graph.artifacts.back().consumers.empty());
  }

  TEST (TieredStorageWorkflow, generates_fork_and_join)
  {
    namespace fork_and_join
      = mcs::testing::tiered_storage::workflow::graph::fork_and_join
      ;

    auto const graph
      { fork_and_join::generate
        ( fork_and_join::Description
          { .prefix_length = 2UL
          , .branch_lengths = {1UL, 2UL, 3UL}
          , .suffix_length = 2UL
          }
        )
      };

    EXPECT_EQ (graph.stages.size(), 10UL);

    auto const joins
      { std::ranges::count_if
        ( graph.stages
        , [] (auto const& stage) noexcept
          {
            return stage.inputs.size() == 3;
          }
        )
      };

    EXPECT_EQ (joins, 1);
  }

  TEST (TieredStorageWorkflow, artifact_content_is_bounded_and_reproducible)
  {
    namespace workflow = mcs::testing::tiered_storage::workflow;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"TieredWorkflowArtifact"}
      };

    auto const graph
      { workflow::graph::chain::generate
        ( workflow::graph::chain::Description {.length = 3UL}
        )
      };

    auto const descriptions
      { workflow::artifact::describe
        ( graph
        , 1025UL
        , 2.0 / 3.0
        , 17UL
        )
      };

    EXPECT_EQ
      ( std::ranges::count_if
        ( descriptions
        , [] (auto const& description)
          {
            return description.persistence.visit
              ( [] (auto const& value) noexcept
                {
                  return std::is_same_v
                    < std::decay_t<decltype (value)>
                    , mcs::tiered_storage::artifact::persistence::Persistent
                    >;
                }
              );
          }
        )
      , 2
      );

    ASSERT_FALSE (descriptions.empty());

    auto const path {temporary.path() / "artifact"};

    workflow::artifact::write (path, descriptions.front(), 128UL);
    workflow::artifact::validate (path, descriptions.front(), 127UL);
  }

  TEST (TieredStorageWorkflow, artifact_validation_reports_read_errors)
  {
    namespace artifact = mcs::testing::tiered_storage::workflow::artifact;
    namespace persistence = mcs::tiered_storage::artifact::persistence;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"TieredWorkflowArtifact"}
      };

    auto const description
      { artifact::Description
        { .size = 1UL
        , .persistence = persistence::Temporary{}
        }
      };

    mcs::testing::require_exception
      ( [&]
        {
          artifact::validate (temporary.path(), description, 1UL);
        }
      , mcs::testing::Assert<mcs::util::syscall::Error>
        { [] (auto const& error) noexcept
          {
            EXPECT_TRUE (std::string_view {error.what()}.starts_with
              ("syscall::read_retrying_on_interrupt (")
            );
          }
        }
      , mcs::testing::Assert<std::system_error>
        { [] (auto const& error) noexcept
          {
            EXPECT_EQ (error.code(), std::errc::is_a_directory);
          }
        }
      );
  }

  TEST ( TieredStorageWorkflow
       , placement_is_reproducible_and_keeps_temporary_local
       )
  {
    namespace workflow = mcs::testing::tiered_storage::workflow;

    auto const graph
      { workflow::graph::chain::generate
        ( workflow::graph::chain::Description {.length = 30UL}
        )
      };
    auto const artifacts
      { workflow::artifact::describe
        ( graph
        , 1UL
        , 2.0 / 3.0
        , 23UL
        )
      };
    auto const first
      { workflow::placement::generate
        ( graph
        , artifacts
        , 4UL
        , 0.75
        , 42UL
        )
      };
    auto const second
      { workflow::placement::generate
        ( graph
        , artifacts
        , 4UL
        , 0.75
        , 42UL
        )
      };

    EXPECT_EQ (first, second);
    workflow::placement::validate (graph, artifacts, first, 4UL);

    ASSERT_FALSE (first.stage_nodes.empty());
    EXPECT_GT
      ( std::ranges::max (first.stage_nodes)
      , std::ranges::min (first.stage_nodes)
      );
  }

  TEST (TieredStorageWorkflow, rejects_non_finite_fractions)
  {
    namespace workflow = mcs::testing::tiered_storage::workflow;

    auto const graph
      { workflow::graph::chain::generate
        ( workflow::graph::chain::Description {.length = 1UL}
        )
      };
    auto const not_a_number {std::numeric_limits<double>::quiet_NaN()};

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = workflow::artifact::describe
            ( graph, 1UL, not_a_number, 1UL
            );
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ( "persistent artifact fraction must be between zero and one"
          )
      );

    auto const artifacts
      { workflow::artifact::describe (graph, 1UL, 1.0, 1UL)
      };

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = workflow::placement::generate
            ( graph, artifacts, 1UL, not_a_number, 1UL
            );
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ( "same-node probability must be between zero and one"
          )
      );
  }

  TEST (TieredStorageWorkflow, temporary_join_inputs_are_colocated)
  {
    namespace workflow = mcs::testing::tiered_storage::workflow;

    auto const graph
      { workflow::graph::fork_and_join::generate
        ( workflow::graph::fork_and_join::Description
          { .prefix_length = 1UL
          , .branch_lengths = {2UL, 2UL, 2UL}
          , .suffix_length = 1UL
          }
        )
      };

    auto const artifacts
      { workflow::artifact::describe
        ( graph
        , 1UL
        , 1.0 / static_cast<double> (graph.artifacts.size())
        , 1UL
        )
      };

    auto const plan
      { workflow::placement::generate
        ( graph
        , artifacts
        , 4UL
        , 0.0
        , 2UL
        )
      };

    workflow::placement::validate (graph, artifacts, plan, 4UL);

    ASSERT_FALSE (plan.stage_nodes.empty());
    EXPECT_EQ
      ( std::ranges::min (plan.stage_nodes)
      , std::ranges::max (plan.stage_nodes)
      );
  }
}
