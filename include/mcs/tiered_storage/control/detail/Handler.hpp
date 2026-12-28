// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <asio/awaitable.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/control/detail/command/Version.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Evict.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Forget.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/List.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Produced.hpp>
#include <mcs/tiered_storage/control/detail/command/artifact/Status.hpp>
#include <mcs/tiered_storage/control/detail/command/service/Abort.hpp>
#include <mcs/tiered_storage/control/detail/command/service/Finalize.hpp>
#include <mcs/tiered_storage/control/detail/command/wait/Cancel.hpp>
#include <mcs/tiered_storage/control/detail/command/wait/List.hpp>
#include <mcs/tiered_storage/control/detail/command/wait/Start.hpp>
#include <mcs/util/not_null.hpp>

namespace mcs::tiered_storage::control::detail
{
  struct Handler
  {
    [[nodiscard]] explicit Handler (util::not_null<Service>);

    [[nodiscard]] auto operator() (command::Version) -> protocol::Version;
    [[nodiscard]] auto operator() (command::artifact::Evict) -> service::Results;
    [[nodiscard]] auto operator() (command::artifact::Forget) -> service::Results;
    [[nodiscard]] auto operator() (command::artifact::List) -> service::Results;
    [[nodiscard]] auto operator() (command::artifact::Produced) -> service::Results;
    [[nodiscard]] auto operator() (command::artifact::Status) -> service::Results;
    auto operator() (command::service::Finalize) -> void;
    auto operator() (command::service::Abort) -> void;
    [[nodiscard]] auto operator() (command::wait::Cancel) -> command::wait::Cancel::Response;
    [[nodiscard]] auto operator() (command::wait::List) -> command::wait::List::Response;
    [[nodiscard]] auto operator() (command::wait::Start) -> asio::awaitable<service::Results>;

  private:
    util::not_null<Service> _service;
  };
}
