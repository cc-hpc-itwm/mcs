// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/configuration/work_queue/NumberOfThreads.hpp>

namespace mcs::tiered_storage::configuration::work_queue
{
  NumberOfThreads::Error::MustBePositive::MustBePositive()
    : tiered_storage::Error {"work queue thread count must be positive"}
  {}

  NumberOfThreads::NumberOfThreads (std::size_t value)
    : _value {value}
  {
    if (_value == 0UL)
    {
      throw Error::MustBePositive{};
    }
  }

  auto NumberOfThreads::value() const noexcept -> std::size_t
  {
    return _value;
  }
}
