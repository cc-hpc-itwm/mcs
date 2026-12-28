// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <functional>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/service/Result.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>
#include <unordered_map>
#include <utility>

namespace mcs::tiered_storage::service
{
  struct Results
  {
    [[nodiscard]] Results() = default;

    [[nodiscard]] auto size() const noexcept -> std::size_t;
    [[nodiscard]] auto at (artifact::Path const&) const -> Result const&;

    // True when every outcome is a Status, including an empty result
    // set. This does not imply that exports have completed.
    //
    [[nodiscard]] auto success() const -> bool;

    template<typename Function>
      requires (std::invocable< Function&
                              , artifact::Path const&
                              , Result const&
                              >
               )
      auto for_each (Function) const -> void;

  private:
    auto add (artifact::Path, Result) -> void;

    using Value = std::unordered_map<artifact::Path, Result>;

    Value _value;

    explicit Results (Value);

    friend struct detail::ResultFactory;
    friend struct serialization::Implementation<Results>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::Results>
  {
    using Type = tiered_storage::service::Results;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

#include "detail/Results.ipp"
