// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/configuration/transfer/BufferSize.hpp>

namespace mcs::tiered_storage::configuration::transfer
{
  BufferSize::Error::MustBePositive::MustBePositive()
    : tiered_storage::Error {"transfer buffer size must be positive"}
  {}

  BufferSize::BufferSize (std::size_t value)
    : _value {value}
  {
    if (_value == 0UL)
    {
      throw Error::MustBePositive{};
    }
  }

  auto BufferSize::value() const noexcept -> std::size_t
  {
    return _value;
  }
}
