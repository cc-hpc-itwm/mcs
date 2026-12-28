// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <initializer_list>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <utility>

namespace mcs::tiered_storage::service
{
  template<typename Storage>
    struct Batch
  {
  protected:
    explicit Batch (Storage);
    explicit Batch (std::initializer_list<typename Storage::value_type>);

    [[nodiscard]] auto storage() const noexcept -> Storage const&;

  private:
    Storage _storage;
  };
}

#include "detail/Batch.ipp"
