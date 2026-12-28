// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/result/Status.hpp>
#include <utility>

namespace mcs::tiered_storage::service::result
{
  Status::Status
    ( artifact::Path path
    , artifact::Persistence persistence
    , artifact::State state
    )
    : _path {std::move (path)}
    , _persistence {std::move (persistence)}
    , _state {std::move (state)}
  {}

  auto Status::path() const noexcept -> artifact::Path const&
  {
    return _path;
  }

  auto Status::persistence() const noexcept -> artifact::Persistence const&
  {
    return _persistence;
  }

  auto Status::state() const noexcept -> artifact::State const&
  {
    return _state;
  }

}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::result::Status>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());
    save (archive, value.persistence());
    save (archive, value.state());

    return archive;
  }

  auto Implementation<tiered_storage::service::result::Status>::input
    ( IArchive& archive
    ) -> Type
  {
    auto path {load<tiered_storage::artifact::Path> (archive)};
    auto persistence {load<tiered_storage::artifact::Persistence> (archive)};
    auto state {load<tiered_storage::artifact::State> (archive)};

    return Type
      { std::move (path)
      , std::move (persistence)
      , std::move (state)
      };
  }
}
