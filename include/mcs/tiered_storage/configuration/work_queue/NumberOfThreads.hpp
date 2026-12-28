// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <mcs/tiered_storage/Error.hpp>

namespace mcs::tiered_storage::configuration::work_queue
{
  struct NumberOfThreads
  {
    struct Error
    {
      struct MustBePositive : public tiered_storage::Error
      {
        MustBePositive();
        ~MustBePositive() override = default;
        MustBePositive (MustBePositive const&) = default;
        MustBePositive (MustBePositive&&) noexcept = default;
        auto operator= (MustBePositive const&) -> MustBePositive& = default;
        auto operator= (MustBePositive&&) noexcept -> MustBePositive& = default;
      };
    };

    [[nodiscard]] explicit NumberOfThreads (std::size_t);

    [[nodiscard]] auto value() const noexcept -> std::size_t;

  private:
    std::size_t _value;
  };
}
