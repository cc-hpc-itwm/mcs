// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/configuration/work_queue/Capacity.hpp>

namespace mcs::tiered_storage::configuration::work_queue
{
  Capacity::Error::MustBePositive::MustBePositive()
    : tiered_storage::Error
      { "work queue maximum queued elements must be positive"
      }
  {}

  Capacity::Capacity (std::size_t value)
    : _value {value}
  {
    if (_value == 0UL)
    {
      throw Error::MustBePositive{};
    }
  }

  auto Capacity::value() const noexcept -> std::size_t
  {
    return _value;
  }
}
