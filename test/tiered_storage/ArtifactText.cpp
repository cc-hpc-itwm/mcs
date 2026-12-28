// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <artifact/detail/StateFactory.hpp>
#include <concepts>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <mcs/serialization/IArchive.hpp>
#include <mcs/serialization/OArchive.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/artifact/State.hpp>
#include <mcs/util/overloaded.hpp>
#include <mcs/util/read/read.hpp>
#include <string>
#include <type_traits>

namespace
{
  [[nodiscard]] auto same_persistence
    ( mcs::tiered_storage::artifact::Persistence const& left
    , mcs::tiered_storage::artifact::Persistence const& right
    ) -> bool
  {
    return left.visit
      ( [&] (auto const& expected)
        {
          using Expected = std::decay_t<decltype (expected)>;

          return right.visit
            ( [] (auto const& actual) noexcept
              {
                return std::is_same_v
                  < Expected
                  , std::decay_t<decltype (actual)>
                  >;
              }
            );
        }
      );
  }

  TEST (TieredStorageArtifactText, persistence_formats_and_reads)
  {
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::artifact::persistence::Temporary;

    static_assert (!std::equality_comparable<Persistence>);
    static_assert (!std::equality_comparable<Temporary>);
    static_assert (!std::equality_comparable<Persistent>);

    struct Case
    {
      Persistence persistence;
      std::string text;
    };
    auto const values
      { std::array
        { Case
          { .persistence = Persistence {Temporary{}}
          , .text = "temporary"
          }
        , Case
          { .persistence = Persistence {Persistent{}}
          , .text = "persistent"
          }
        }
      };

    std::ranges::for_each
      ( values
      , [] (Case const& value)
        {
          EXPECT_EQ (fmt::format ("{}", value.persistence), value.text);
          EXPECT_TRUE
            ( same_persistence
              ( mcs::util::read::read<Persistence> (value.text)
              , value.persistence
              )
            );
        }
      );

    EXPECT_FALSE
      ( same_persistence (values[0].persistence, values[1].persistence)
      );
  }

  TEST (TieredStorageArtifactText, state_formats)
  {
    using mcs::tiered_storage::artifact::State;
    using mcs::tiered_storage::artifact::detail::StateFactory;
    using mcs::tiered_storage::artifact::state::BackingOnly;
    using mcs::tiered_storage::artifact::state::Copying;
    using mcs::tiered_storage::artifact::state::ExportFailed;
    using mcs::tiered_storage::artifact::state::LocalAndBacking;
    using mcs::tiered_storage::artifact::state::LocalDirty;
    using mcs::tiered_storage::artifact::state::LocalTemporary;
    using mcs::tiered_storage::artifact::state::Released;

    struct Case
    {
      State state;
      std::string text;
    };
    auto const values
      { std::array
        { Case
          { .state = StateFactory::make (LocalTemporary{})
          , .text = "local_temporary"
          }
        , Case
          { .state = StateFactory::make (LocalDirty{})
          , .text = "local_dirty"
          }
        , Case
          { .state = StateFactory::make (Copying{})
          , .text = "copying"
          }
        , Case
          { .state = StateFactory::make (LocalAndBacking{})
          , .text = "local_and_backing"
          }
        , Case
          { .state = StateFactory::make (Released{})
          , .text = "released"
          }
        , Case
          { .state = StateFactory::make (ExportFailed {"failure"})
          , .text = "export_failed"
          }
        , Case
          { .state = StateFactory::make (BackingOnly{})
          , .text = "backing_only"
          }
        }
      };

    std::ranges::for_each
      ( values
      , [] (Case const& value)
        {
          EXPECT_EQ (fmt::format ("{}", value.state), value.text);
        }
      );
  }

  TEST (TieredStorageArtifactText, export_failure_state_serializes_error)
  {
    using mcs::tiered_storage::artifact::State;
    using mcs::tiered_storage::artifact::detail::StateFactory;
    using mcs::tiered_storage::artifact::state::ExportFailed;

    auto const state {StateFactory::make (ExportFailed {"export failed"})};
    auto const bytes {mcs::serialization::OArchive {state}.bytes()};
    auto archive {mcs::serialization::IArchive {bytes}};
    auto const restored {mcs::serialization::load<State> (archive)};

    auto const error
      { restored.visit
        ( mcs::util::overloaded
          { [] (ExportFailed const& failed) noexcept
            {
              return &failed.error;
            }
          , [] (auto const&) noexcept -> std::string const*
            {
              return nullptr;
            }
          }
        )
      };

    ASSERT_NE (error, nullptr) << fmt::format ("restored state: {}", restored);
    EXPECT_EQ (*error, "export failed");
  }
}
