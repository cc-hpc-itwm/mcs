// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/artifact/State.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>

namespace mcs::tiered_storage::service::result
{
  class Status
  {
  public:
    [[nodiscard]] auto path() const noexcept -> artifact::Path const&;
    [[nodiscard]] auto persistence
      (
      ) const noexcept -> artifact::Persistence const&
      ;
    [[nodiscard]] auto state() const noexcept -> artifact::State const&;

  private:
    Status (artifact::Path, artifact::Persistence, artifact::State);

    artifact::Path _path;
    artifact::Persistence _persistence;
    artifact::State _state;

    friend struct service::detail::ResultFactory;
    friend struct serialization::Implementation<Status>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::result::Status>
  {
    using Type = tiered_storage::service::result::Status;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
