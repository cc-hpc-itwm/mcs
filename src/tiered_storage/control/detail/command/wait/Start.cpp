// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <chrono>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/control/detail/command/wait/Start.hpp>
#include <utility>

namespace mcs::tiered_storage::control::detail::command::wait
{
  auto make_start
    ( tiered_storage::service::Artifacts artifacts
    , tiered_storage::service::wait::CorrelationID correlation_id
    , std::chrono::milliseconds timeout
    ) -> Start
  {
    return Start
      { .artifacts = std::move (artifacts)
      , .correlation_id = std::move (correlation_id)
      , .timeout = timeout
      };
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::control::detail::command::wait::Start>
    ::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.artifacts);
    save (archive, value.correlation_id);

    return save (archive, value.timeout.count());
  }

  auto Implementation<tiered_storage::control::detail::command::wait::Start>
    ::input
    ( IArchive& archive
    ) -> Type
  {
    auto artifacts {load<decltype (Type::artifacts)> (archive)};
    auto correlation_id {load<decltype (Type::correlation_id)> (archive)};

    return tiered_storage::control::detail::command::wait::make_start
      ( std::move (artifacts)
      , std::move (correlation_id)
      , std::chrono::milliseconds {load<std::chrono::milliseconds::rep> (archive)}
      );
  }
}
