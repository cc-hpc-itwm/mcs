// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/Result.hpp>
#include <mcs/tiered_storage/service/result/TimedOut.hpp>
#include <mcs/tiered_storage/service/result/Unknown.hpp>
#include <service/detail/ResultFactory.hpp>
#include <utility>

namespace mcs::tiered_storage::service
{
  Result::Result (Value value)
    : _value {std::move (value)}
  {}

  Result::Result (result::Status value)
    : Result {Value {std::move (value)}}
  {}

  Result::Result (result::Unknown value)
    : Result {Value {std::move (value)}}
  {}

  Result::Result (result::Invalid value)
    : Result {Value {std::move (value)}}
  {}

  Result::Result (result::Conflict value)
    : Result {Value {std::move (value)}}
  {}

  Result::Result (result::Unavailable value)
    : Result {Value {std::move (value)}}
  {}

  Result::Result (result::TimedOut value)
    : Result {Value {std::move (value)}}
  {}

  Result::Result (result::Failed value)
    : Result {Value {std::move (value)}}
  {}
}

namespace mcs::tiered_storage::service::detail
{
  auto ResultFactory::make_status
    ( artifact::Path path
    , artifact::Persistence persistence
    , artifact::State state
    ) -> result::Status
  {
    return result::Status
      { std::move (path)
      , std::move (persistence)
      , std::move (state)
      };
  }

  auto ResultFactory::make (result::Status value) -> Result
  {
    return Result {std::move (value)};
  }

  auto ResultFactory::make (error::conflict::Artifact value) -> Result
  {
    return Result {result::Conflict {std::move (value)}};
  }

  auto ResultFactory::make (error::conflict::Exists value) -> Result
  {
    return Result {result::Conflict {std::move (value)}};
  }

  auto ResultFactory::make (error::failed::Export value) -> Result
  {
    return Result {result::Failed {std::move (value)}};
  }

  auto ResultFactory::make (error::failed::Unexpected value) -> Result
  {
    return Result {result::Failed {std::move (value)}};
  }

  auto ResultFactory::make (error::failed::io::Close value) -> Result
  {
    return Result {result::Failed {std::move (value)}};
  }

  auto ResultFactory::make (error::failed::io::Read value) -> Result
  {
    return Result {result::Failed {std::move (value)}};
  }

  auto ResultFactory::make (error::failed::io::Remove value) -> Result
  {
    return Result {result::Failed {std::move (value)}};
  }

  auto ResultFactory::make (error::failed::io::Write value) -> Result
  {
    return Result {result::Failed {std::move (value)}};
  }

  auto ResultFactory::make (error::invalid::Argument value) -> Result
  {
    return Result {result::Invalid {std::move (value)}};
  }

  auto ResultFactory::make (error::invalid::Validation value) -> Result
  {
    return Result {result::Invalid {std::move (value)}};
  }

  auto ResultFactory::make (error::unavailable::Aborted value) -> Result
  {
    return Result {result::Unavailable {std::move (value)}};
  }

  auto ResultFactory::make (error::unavailable::Artifact value) -> Result
  {
    return Result {result::Unavailable {std::move (value)}};
  }

  auto ResultFactory::make (error::unavailable::Backing value) -> Result
  {
    return Result {result::Unavailable {std::move (value)}};
  }

  auto ResultFactory::make (error::unavailable::Cancelled value) -> Result
  {
    return Result {result::Unavailable {std::move (value)}};
  }

  auto ResultFactory::make (error::unavailable::Closed value) -> Result
  {
    return Result {result::Unavailable {std::move (value)}};
  }

  auto ResultFactory::make (error::unavailable::Persistence value) -> Result
  {
    return Result {result::Unavailable {std::move (value)}};
  }

  auto ResultFactory::make (error::unavailable::Transition value) -> Result
  {
    return Result {result::Unavailable {std::move (value)}};
  }

  auto ResultFactory::make_unknown() -> Result
  {
    return Result {result::Unknown{}};
  }

  auto ResultFactory::make_timed_out() -> Result
  {
    return Result {result::TimedOut{}};
  }

  auto ResultFactory::make_results() -> Results
  {
    return Results {};
  }

  auto ResultFactory::add
    ( Results& results
    , artifact::Path path
    , Result outcome
    ) -> void
  {
    results.add (std::move (path), std::move (outcome));
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::result::Unknown>::output
    ( OArchive& archive
    , Type const&
    ) -> OArchive&
  {
    return archive;
  }

  auto Implementation<tiered_storage::service::result::Unknown>::input
    ( IArchive&
    ) -> Type
  {
    return Type{};
  }

  auto Implementation<tiered_storage::service::result::TimedOut>::output
    ( OArchive& archive
    , Type const&
    ) -> OArchive&
  {
    return archive;
  }

  auto Implementation<tiered_storage::service::result::TimedOut>::input
    ( IArchive&
    ) -> Type
  {
    return Type{};
  }

  auto Implementation<tiered_storage::service::Result>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value._value);

    return archive;
  }

  auto Implementation<tiered_storage::service::Result>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Value> (archive)};
  }
}
