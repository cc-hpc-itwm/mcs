// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>
#include <mcs/tiered_storage/Error.hpp>

namespace mcs::tiered_storage::configuration::backing
{
  struct PollInterval
  {
    struct Error
    {
      struct MustBePositive : public tiered_storage::Error
      {
        MustBePositive();
      };
    };

    [[nodiscard]] explicit PollInterval (std::chrono::milliseconds);
    [[nodiscard]] auto value() const noexcept -> std::chrono::milliseconds;

  private:
    std::chrono::milliseconds _value;
  };
}
