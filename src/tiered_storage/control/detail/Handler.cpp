// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/control/detail/Handler.hpp>
#include <utility>

namespace mcs::tiered_storage::control::detail
{
  using ProtocolVersion = mcs::tiered_storage::control::protocol::Version;

  Handler::Handler (util::not_null<Service> service)
    : _service {service}
  {}

  auto Handler::operator() (command::Version) -> ProtocolVersion
  {
    return ProtocolVersion {};
  }

  auto Handler::operator() (command::artifact::Evict command) -> service::Results
  {
    return _service->evict (command.paths);
  }

  auto Handler::operator() (command::artifact::Forget command) -> service::Results
  {
    return _service->forget (command.paths);
  }

  auto Handler::operator() (command::artifact::List) -> service::Results
  {
    return _service->list();
  }

  auto Handler::operator() (command::artifact::Produced command) -> service::Results
  {
    return _service->produced (command.artifacts, command.retry);
  }

  auto Handler::operator() (command::artifact::Status command) -> service::Results
  {
    return _service->status (command.paths);
  }

  auto Handler::operator() (command::service::Finalize) -> void
  {
    return _service->finalize();
  }

  auto Handler::operator() (command::service::Abort) -> void
  {
    return _service->abort();
  }

  auto Handler::operator() (command::wait::Cancel command) -> command::wait::Cancel::Response
  {
    return _service->cancel (command.id);
  }

  auto Handler::operator() (command::wait::List) -> command::wait::List::Response
  {
    return _service->list_wait();
  }

  auto Handler::operator()
    ( command::wait::Start command
    ) -> asio::awaitable<service::Results>
  {
    co_return co_await _service->wait
      ( command.artifacts, std::move (command.correlation_id), command.timeout
      );
  }
}
