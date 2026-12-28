// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <filesystem>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <mcs/Error.hpp>
#include <mcs/testing/UniqTemporaryDirectory.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/tiered_storage/Configuration.hpp>
#include <mcs/tiered_storage/Error.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/bin/provider/Options.hpp>
#include <mcs/tiered_storage/bin/provider/make_configuration.hpp>
#include <mcs/tiered_storage/configuration/Backing.hpp>
#include <mcs/tiered_storage/configuration/Mountpoint.hpp>
#include <mcs/tiered_storage/configuration/backing/PollInterval.hpp>
#include <mcs/tiered_storage/configuration/transfer/BufferSize.hpp>
#include <mcs/tiered_storage/configuration/work_queue/Capacity.hpp>
#include <mcs/tiered_storage/configuration/work_queue/NumberOfThreads.hpp>
#include <mcs/tiered_storage/control/Error.hpp>
#include <mcs/tiered_storage/control/Path.hpp>
#include <mcs/tiered_storage/control/error/ProtocolVersionMismatch.hpp>
#include <mcs/tiered_storage/error/Overlapping.hpp>
#include <mcs/tiered_storage/require_pairwise_disjoint_paths.hpp>
#include <mcs/tiered_storage/service/Error.hpp>
#include <mcs/util/AbsolutePath.hpp>
#include <mcs/util/FMT/STD/FILESYSTEM/Path.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/command_line/Schema.hpp>
#include <mcs/util/overloaded.hpp>
#include <stdexcept>
#include <string>
#include <tuple>
#include <variant>

namespace
{
  TEST (TieredStorageConfiguration, overlap_reports_all_directories)
  {
    using namespace mcs::tiered_storage;
    using namespace mcs::tiered_storage::configuration;
    using mcs::util::FMT::STD::FILESYSTEM::Path;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"DirectoryRoles"}
      };
    auto const root {temporary.path()};
    auto const local {Mountpoint {root / "local"}};
    auto const backing {Backing {root / "backing"}};
    auto const control_directory {control::Path {root}};

    mcs::testing::require_exception
      ( [&]
        {
          mcs::tiered_storage::require_pairwise_disjoint_paths
            ( local
            , backing
            , control_directory
            );
        }
      , mcs::testing::Assert<mcs::tiered_storage::error::Overlapping>
        { [&] (auto const& error)
          {
            auto directory_index {std::size_t{}};

            error.for_each_directory
              ( mcs::util::overloaded
                { [&] (Mountpoint const& directory)
                  {
                    EXPECT_EQ (directory_index++, 0U);
                    EXPECT_EQ (directory.path(), local.path());
                  }
                , [&] (Backing const& directory)
                  {
                    EXPECT_EQ (directory_index++, 1U);
                    EXPECT_EQ (directory.path(), backing.path());
                  }
                , [&] (control::Path const& directory)
                  {
                    EXPECT_EQ (directory_index++, 2U);
                    EXPECT_EQ (directory.path(), root);
                  }
                }
              );
            EXPECT_EQ (directory_index, 3U);

            auto visitor
              { [visited = std::size_t{}] (auto const&) mutable noexcept
                {
                  return visited++;
                }
              };
            error.for_each_directory (visitor);
            EXPECT_EQ (visitor (local), 0U);

            EXPECT_EQ
              ( error.what()
              , fmt::format
                ( "Directories must be pairwise disjoint: "
                  "mcs::tiered_storage::configuration::Mountpoint {}, "
                  "mcs::tiered_storage::configuration::Backing {}, "
                  "mcs::tiered_storage::control::Path {}."
                , Path {local.path()}
                , Path {backing.path()}
                , Path {root}
                )
              );
          }
        }
      );
  }

  TEST (TieredStorageConfiguration, typed_errors_share_a_public_base)
  {
    using namespace mcs::tiered_storage;
    using configuration::backing::PollInterval;
    using mcs::tiered_storage::error::Overlapping;
    using configuration::transfer::BufferSize;
    using configuration::work_queue::Capacity;
    using configuration::work_queue::NumberOfThreads;

    static_assert (std::derived_from<Error, mcs::Error>);
    static_assert (std::derived_from<service::Error, Error>);
    static_assert (std::derived_from<control::Error, Error>);
    static_assert
      ( std::derived_from
          <control::error::ProtocolVersionMismatch, control::Error>
      );
    static_assert
      (std::derived_from<PollInterval::Error::MustBePositive, Error>);
    static_assert
      (std::derived_from<BufferSize::Error::MustBePositive, Error>);
    static_assert (std::derived_from<Capacity::Error::MustBePositive, Error>);
    static_assert
      (std::derived_from<NumberOfThreads::Error::MustBePositive, Error>);
    static_assert (std::derived_from<Overlapping, Error>);
    static_assert (std::derived_from<Overlapping, mcs::Error>);

    mcs::testing::require_exception
      ( []
        {
          std::ignore = BufferSize {std::size_t{}};
        }
      , mcs::testing::Assert<Error>
        { [] (Error const& error)
          {
            EXPECT_STREQ
              (error.what(), "transfer buffer size must be positive");
          }
        }
      );
  }

  TEST (TieredStorageConfiguration, tuning_defaults_and_nondefault_values)
  {
    using mcs::tiered_storage::Configuration;
    using mcs::tiered_storage::configuration::Backing;
    using mcs::tiered_storage::configuration::Mountpoint;
    using mcs::tiered_storage::configuration::backing::PollInterval;
    using mcs::tiered_storage::configuration::transfer::BufferSize;
    using mcs::tiered_storage::configuration::work_queue::Capacity;
    using mcs::tiered_storage::configuration::work_queue::NumberOfThreads;
    using QueueConfiguration
      = mcs::tiered_storage::configuration::work_queue::Configuration
      ;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"ConfigurationTuning"}
      };
    auto const local {Mountpoint {temporary.path() / "local"}};
    auto const backing {Backing {temporary.path() / "backing"}};

    auto const configuration {Configuration {local, backing}};

    auto const& defaults {configuration.tuning()};
    EXPECT_EQ
      ( defaults.backing_poll_interval.value()
      , std::chrono::milliseconds {250}
      );
    EXPECT_EQ (defaults.transfer_buffer_size.value(), 1048576UL);
    EXPECT_EQ (defaults.export_queue.number_of_threads.value(), 1UL);
    EXPECT_EQ (defaults.export_queue.capacity.value(), 64UL);
    EXPECT_EQ (defaults.import_queue.number_of_threads.value(), 1UL);
    EXPECT_EQ (defaults.import_queue.capacity.value(), 64UL);

    auto const tuned
      { Configuration
        { local
        , backing
        , Configuration::Tuning
          { .export_queue = QueueConfiguration
              { .number_of_threads = NumberOfThreads {2UL}
              , .capacity = Capacity {3UL}
              }
          , .backing_poll_interval = PollInterval
              { std::chrono::milliseconds {17}
              }
          , .transfer_buffer_size = BufferSize {31UL}
          }
        }
      };

    auto const& tuning {tuned.tuning()};
    EXPECT_EQ (tuning.export_queue.number_of_threads.value(), 2UL);
    EXPECT_EQ (tuning.export_queue.capacity.value(), 3UL);
    EXPECT_EQ (tuning.import_queue.number_of_threads.value(), 1UL);
    EXPECT_EQ (tuning.import_queue.capacity.value(), 64UL);
    EXPECT_EQ
      ( tuning.backing_poll_interval.value()
      , std::chrono::milliseconds {17}
      );
    EXPECT_EQ (tuning.transfer_buffer_size.value(), 31UL);
  }

  TEST (TieredStorageConfiguration, rejects_overlapping_storage_roots)
  {
    using namespace mcs::tiered_storage;
    using configuration::Backing;
    using configuration::Mountpoint;
    using mcs::util::FMT::STD::FILESYSTEM::Path;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"OverlappingRoots"}
      };
    auto const local {temporary.path() / "local"};
    auto const backing {local / "nested"};

    mcs::testing::require_exception
      ( [&]
        {
          auto const configuration
            { Configuration { Mountpoint {local}
                            , Backing {backing}
                            }
            };
        }
      , mcs::testing::Assert<error::Overlapping>
        { [&] (auto const& error)
          {
            EXPECT_EQ
              ( error.what()
              , fmt::format
                ( "Directories must be pairwise disjoint: "
                  "mcs::tiered_storage::configuration::Mountpoint {}, "
                  "mcs::tiered_storage::configuration::Backing {}."
                , Path {local}
                , Path {backing}
                )
              );
          }
        }
      );
  }

  TEST (TieredStorageConfiguration, provider_preserves_unset_tuning_defaults)
  {
    using namespace mcs::tiered_storage;
    namespace provider = bin::provider;

    auto const arguments {std::array {"--mcs-import-queue-capacity=9"}};
    auto const parsed
      { mcs::util::arguments::View {arguments.data(), arguments.size()}.parse
        ( mcs::util::command_line::Schema{}
        .add (provider::option::import_queue_capacity)
        )
      };

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"ProviderTuning"}
      };

    auto const configuration
      { provider::make_configuration
          ( configuration::Mountpoint {temporary.path() / "local"}
          , configuration::Backing {temporary.path() / "backing"}
          , temporary.path() / "control"
          , parsed
          )
      };

    auto const& tuning {configuration.tuning()};
    EXPECT_EQ (tuning.import_queue.capacity.value(), 9UL);
    EXPECT_EQ (tuning.import_queue.number_of_threads.value(), 1UL);
    EXPECT_EQ (tuning.export_queue.capacity.value(), 64UL);
  }

  TEST (TieredStorageConfiguration, backing_poll_interval_must_be_positive)
  {
    using mcs::tiered_storage::configuration::backing::PollInterval;

    std::ranges::for_each
      ( std::array
        { std::chrono::milliseconds::zero()
        , std::chrono::milliseconds {-1}
        }
      , [] (auto const interval)
        {
          mcs::testing::require_exception
            ( [&]
              {
                std::ignore = PollInterval {interval};
              }
            , mcs::testing::assert_type_and_what
                < PollInterval::Error::MustBePositive
                > ("backing poll interval must be positive")
            );
        }
      );
  }

  TEST (TieredStorageConfiguration, transfer_buffer_size_must_be_positive)
  {
    using mcs::tiered_storage::configuration::transfer::BufferSize;

    mcs::testing::require_exception
      ( []
        {
          std::ignore = BufferSize {std::size_t{}};
        }
      , mcs::testing::assert_type_and_what
          < BufferSize::Error::MustBePositive
          > ("transfer buffer size must be positive")
      );
  }

  static_assert
    ( !std::same_as
      < mcs::tiered_storage::configuration::Mountpoint
      , mcs::tiered_storage::configuration::Backing
      >
    );
  static_assert
    ( std::constructible_from
      < mcs::tiered_storage::configuration::Mountpoint
      , std::filesystem::path
      >
    );
  static_assert
    ( std::constructible_from
      < mcs::tiered_storage::configuration::Backing
      , std::filesystem::path
      >
    );
  static_assert
    ( std::constructible_from
      < mcs::tiered_storage::artifact::Path
      , std::filesystem::path
      >
    );

  TEST (TieredStorageConfiguration, hard_paths_convert_to_filesystem_paths)
  {
    using mcs::tiered_storage::configuration::Backing;
    using mcs::tiered_storage::configuration::Mountpoint;

    auto const path {std::filesystem::path {"/tiered/storage"}};
    auto const mountpoint {Mountpoint {path}};
    auto const backing {Backing {path}};
    auto const path_value {mcs::tiered_storage::artifact::Path {path}};

    EXPECT_EQ (mountpoint.path(), path);
    EXPECT_EQ (backing.path(), path);
    EXPECT_EQ (path_value.path(), path);
  }

  TEST (TieredStorageConfiguration, mountpoint_requires_absolute_path)
  {
    mcs::testing::require_exception
      ( []
        {
          std::ignore = mcs::tiered_storage::configuration::Mountpoint
            { std::filesystem::path {"relative/mount"}
            };
        }
      , mcs::testing::assert_type
          < mcs::util::AbsolutePath::Error::MustBeAbsolute
          >()
      );
  }

  TEST (TieredStorageConfiguration, backing_requires_absolute_path)
  {
    mcs::testing::require_exception
      ( []
        {
          std::ignore = mcs::tiered_storage::configuration::Backing
            { std::filesystem::path {"relative/backing"}
            };
        }
      , mcs::testing::assert_type
          < mcs::util::AbsolutePath::Error::MustBeAbsolute
          >()
      );
  }

  TEST (TieredStorageConfiguration, rejects_parent_components_in_mountpoint)
  {
    using namespace mcs::tiered_storage;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"MountpointParentComponent"}
      };

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = Configuration
            { configuration::Mountpoint
                {temporary.path() / "local/unused/../mount"}
            , configuration::Backing {temporary.path() / "backing"}
            };
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ("mountpoint path must not contain '..' components")
      );
  }

  TEST (TieredStorageConfiguration, storage_roots_require_valid_utf8)
  {
    auto const invalid
      { std::filesystem::path {std::string {"/storage/"} + "\xff"}
      };

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = mcs::tiered_storage::configuration::Mountpoint
            { invalid
            };
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ( "tiered-storage paths must contain valid UTF-8"
          )
      );
    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = mcs::tiered_storage::configuration::Backing
            { invalid
            };
        }
      , mcs::testing::assert_type_and_what<std::invalid_argument>
          ( "tiered-storage paths must contain valid UTF-8"
          )
      );
  }
}
