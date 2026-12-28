// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <chrono>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fmt/format.h>
#include <mcs/tiered_storage/bin/provider/Options.hpp>
#include <mcs/tiered_storage/bin/provider/make_configuration.hpp>
#include <mcs/tiered_storage/configuration/backing/PollInterval.hpp>
#include <mcs/tiered_storage/configuration/transfer/BufferSize.hpp>
#include <mcs/tiered_storage/configuration/work_queue/Capacity.hpp>
#include <mcs/tiered_storage/configuration/work_queue/NumberOfThreads.hpp>
#include <mcs/tiered_storage/control/Path.hpp>
#include <mcs/tiered_storage/require_pairwise_disjoint_paths.hpp>
#include <mcs/util/read/integer.hpp>
#include <mcs/util/read/read.hpp>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace
{
  template<typename Integer>
    [[nodiscard]] auto option_value
      ( std::string_view option
      , std::string_view text
      ) -> Integer
  try
  {
    return mcs::util::read::read<Integer> (text.data(), text.size());
  }
  catch (...)
  {
    std::throw_with_nested
      ( std::invalid_argument
        { fmt::format ("{} requires a positive integer", option)
        }
      );
  }

  template<typename Value>
    [[nodiscard]] auto size_option
      ( mcs::util::command_line::Parsed const& options
      , std::string_view name
      , Value default_value
      ) -> Value
  {
    return options.value_or
      ( name
      , [name] (std::string_view text)
        {
          auto const label {fmt::format ("--{}", name)};

          return Value {option_value<std::size_t> (label, text)};
        }
      , default_value
      );
  }
}

namespace mcs::tiered_storage::bin::provider
{
  auto make_configuration
    ( configuration::Mountpoint mountpoint
    , configuration::Backing backing
    , std::filesystem::path const& control_path
    , util::command_line::Parsed const& options
    ) -> Configuration
  {
    using configuration::backing::PollInterval;

    auto const control {control::Path {control_path}};
    require_pairwise_disjoint_paths (mountpoint, backing, control);

    auto const defaults {Configuration::Tuning{}};

    auto const poll_interval
      { options.value_or
          ( option::backing_poll_milliseconds
          , [] (std::string_view text)
            {
              auto const name
                { fmt::format ("--{}", option::backing_poll_milliseconds)
                };

              return PollInterval
                { std::chrono::milliseconds
                  { option_value<std::chrono::milliseconds::rep> (name, text)
                  }
                };
            }
          , defaults.backing_poll_interval
          )
      };

    auto const buffer_size
      { size_option
          ( options
          , option::transfer_buffer_bytes
          , defaults.transfer_buffer_size
          )
      };

    auto const queue
      { [&options]
          ( std::string_view workers
          , std::string_view capacity
          , configuration::work_queue::Configuration const& default_queue
          )
        {
          return configuration::work_queue::Configuration
            { .number_of_threads = size_option
                ( options
                , workers
                , default_queue.number_of_threads
                )
            , .capacity = size_option
                ( options
                , capacity
                , default_queue.capacity
                )
            };
        }
      };

    return Configuration
      { std::move (mountpoint)
      , std::move (backing)
      , Configuration::Tuning
        { .export_queue = queue
            ( option::export_worker_count
            , option::export_queue_capacity
            , defaults.export_queue
            )
        , .import_queue = queue
            ( option::import_worker_count
            , option::import_queue_capacity
            , defaults.import_queue
            )
        , .backing_poll_interval = poll_interval
        , .transfer_buffer_size = buffer_size
        }
      };
  }
}
