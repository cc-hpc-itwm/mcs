// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <chrono>
#include <mcs/serialization/STD/optional.hpp>
#include <mcs/serialization/STD/unordered_map.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/wait/Status.hpp>
#include <utility>

namespace mcs::tiered_storage::service::wait
{
  Status::Status
    ( ID id
    , CorrelationID correlation_id
    , std::chrono::milliseconds elapsed
    , std::optional<std::chrono::milliseconds> timeout
    , std::size_t requested_count
    , Pending pending
    )
      : _id {std::move (id)}
      , _correlation_id {std::move (correlation_id)}
      , _elapsed {elapsed}
      , _timeout {timeout}
      , _requested_count {requested_count}
      , _pending {std::move (pending)}
  {}

  auto Status::id() const noexcept -> ID const&
  {
    return _id;
  }

  auto Status::correlation_id() const noexcept -> CorrelationID const&
  {
    return _correlation_id;
  }

  auto Status::elapsed() const noexcept -> std::chrono::milliseconds
  {
    return _elapsed;
  }

  auto Status::timeout() const noexcept -> std::optional<std::chrono::milliseconds>
  {
    return _timeout;
  }

  auto Status::requested_count() const noexcept -> std::size_t
  {
    return _requested_count;
  }

  auto Status::pending() const noexcept -> Pending const&
  {
    return _pending;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::wait::Status>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.id());
    save (archive, value.correlation_id());
    save (archive, value.elapsed().count());

    // \todo serialization for chrono
    auto const timeout {value.timeout()};
    save
      ( archive
      , timeout
        ? std::optional<std::chrono::milliseconds::rep> {timeout->count()}
        : std::nullopt
      );

    save (archive, value.requested_count());

    return save (archive, value.pending());
  }

  auto Implementation<tiered_storage::service::wait::Status>::input
    ( IArchive& archive
    ) -> Type
  {
    using namespace tiered_storage::service::wait;
    using std::chrono::milliseconds;

    auto id {load<ID> (archive)};
    auto correlation_id {load<CorrelationID> (archive)};
    auto const elapsed {load<milliseconds::rep> (archive)};
    auto const timeout {load<std::optional<milliseconds::rep>> (archive)};
    auto const requested_count {load<std::size_t> (archive)};

    return Type
      { std::move (id)
      , std::move (correlation_id)
      , milliseconds {elapsed}
      , timeout ? std::optional<milliseconds> {milliseconds {*timeout}}
                : std::nullopt
      , requested_count
      , load<Type::Pending> (archive)
      };
  }
}
