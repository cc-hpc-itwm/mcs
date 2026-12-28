// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>
#include <mcs/tiered_storage/configuration/Backing.hpp>
#include <mcs/tiered_storage/configuration/Mountpoint.hpp>
#include <mcs/tiered_storage/configuration/backing/PollInterval.hpp>
#include <mcs/tiered_storage/configuration/transfer/BufferSize.hpp>
#include <mcs/tiered_storage/configuration/work_queue/Configuration.hpp>

namespace mcs::tiered_storage
{
  struct Configuration
  {
    struct Tuning
    {
      configuration::work_queue::Configuration export_queue{};
      configuration::work_queue::Configuration import_queue{};
      configuration::backing::PollInterval backing_poll_interval
        { std::chrono::milliseconds {250}
        };
      configuration::transfer::BufferSize transfer_buffer_size {1UL << 20UL};
    };

    // Both constructors reject mountpoints containing ".." and throw
    // tiered_storage::error::Overlapping if roots are not disjoint.
    // Path resolution errors propagate.
    //
    Configuration (configuration::Mountpoint, configuration::Backing);
    Configuration (configuration::Mountpoint, configuration::Backing, Tuning);

    [[nodiscard]] auto mountpoint
      (
      ) const noexcept -> configuration::Mountpoint const&
      ;
    [[nodiscard]] auto backing
      (
      ) const noexcept -> configuration::Backing const&
      ;

    [[nodiscard]] auto tuning() const noexcept -> Tuning const&;

  private:
    configuration::Mountpoint _mountpoint;
    configuration::Backing _backing;
    Tuning _tuning;
  };
}
