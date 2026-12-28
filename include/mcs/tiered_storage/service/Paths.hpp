// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <initializer_list>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/service/Batch.hpp>
#include <mcs/tiered_storage/service/detail/BatchAccess.fwd.hpp>
#include <unordered_set>

namespace mcs::tiered_storage::service
{
  struct Paths : private Batch<std::unordered_set<artifact::Path>>
  {
    [[nodiscard]] Paths (std::unordered_set<artifact::Path>);
    [[nodiscard]] Paths (std::initializer_list<artifact::Path>);

  private:
    using Storage = std::unordered_set<artifact::Path>;
    using Base = Batch<Storage>;

    friend struct detail::BatchAccess;
    friend struct serialization::Implementation<Paths>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::Paths>
  {
    using Type = tiered_storage::service::Paths;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
