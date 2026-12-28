// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/Configuration.hpp>
#include <mcs/tiered_storage/require_pairwise_disjoint_paths.hpp>
#include <stdexcept>
#include <utility>

namespace mcs::tiered_storage
{
  Configuration::Configuration
    ( configuration::Mountpoint mountpoint
    , configuration::Backing backing
    )
    : Configuration {std::move (mountpoint), std::move (backing), Tuning{}}
  {}

  Configuration::Configuration
    ( configuration::Mountpoint mountpoint
    , configuration::Backing backing
    , Tuning tuning
    )
    : _mountpoint {std::move (mountpoint)}
    , _backing {std::move (backing)}
    , _tuning {std::move (tuning)}
  {
    for (auto const& component : _mountpoint.path())
    {
      if (component == "..")
      {
        throw std::invalid_argument
          {"mountpoint path must not contain '..' components"};
      }
    }

    require_pairwise_disjoint_paths (_mountpoint, _backing);
  }

  auto Configuration::mountpoint
    (
    ) const noexcept -> configuration::Mountpoint const&
  {
    return _mountpoint;
  }

  auto Configuration::backing() const noexcept -> configuration::Backing const&
  {
    return _backing;
  }

  auto Configuration::tuning() const noexcept -> Tuning const&
  {
    return _tuning;
  }
}
