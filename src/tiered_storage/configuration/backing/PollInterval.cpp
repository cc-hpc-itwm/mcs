// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/configuration/backing/PollInterval.hpp>

namespace mcs::tiered_storage::configuration::backing
{
  PollInterval::Error::MustBePositive::MustBePositive()
    : tiered_storage::Error {"backing poll interval must be positive"}
  {}

  PollInterval::PollInterval (std::chrono::milliseconds value)
    : _value {value}
  {
    if (_value <= std::chrono::milliseconds::zero())
    {
      throw Error::MustBePositive{};
    }
  }

  auto PollInterval::value() const noexcept -> std::chrono::milliseconds
  {
    return _value;
  }
}
