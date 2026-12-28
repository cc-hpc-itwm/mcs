// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/control/error/ProtocolVersionMismatch.hpp>
#include <utility>

namespace mcs::tiered_storage::control
{
  template<rpc::is_protocol Protocol>
    template<typename Executor>
      Client<Protocol>::Client
        ( Executor& executor
        , util::ASIO::Connectable<Protocol> connectable
        )
          : _client
            { rpc::make_client
                < Protocol
                , detail::Dispatcher
                , rpc::access_policy::Concurrent
                >
                ( executor
                , std::move (connectable)
                )
            }
      {
        if ( auto const version
             { _client.template call<detail::command::Version>()
             }
           ; version != protocol::Version {}
           )
        {
          throw error::ProtocolVersionMismatch
            { protocol::Version {}
            , version
            };
        }
      }

  template<rpc::is_protocol Protocol>
    Client<Protocol>::Artifact::Artifact (Connection client)
      : _client {std::move (client)}
  {}

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::artifact() const -> Artifact
  {
    return Artifact {_client};
  }

  template<rpc::is_protocol Protocol>
    Client<Protocol>::Wait::Wait (Connection client)
      : _client {std::move (client)}
  {}

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::wait() const -> Wait
  {
    return Wait {_client};
  }

  template<rpc::is_protocol Protocol>
    Client<Protocol>::Service::Service (Connection client)
      : _client {std::move (client)}
  {}

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::service() const -> Service
  {
    return Service {_client};
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Artifact::produced
      ( service::Artifacts artifacts
      , bool retry
      ) const -> service::Results
  {
    return _client.template call<detail::command::artifact::Produced>
      ( std::move (artifacts)
      , retry
      );
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Artifact::evict
      ( service::Paths paths
      ) const -> service::Results
  {
    return _client.template call<detail::command::artifact::Evict>
      ( std::move (paths)
      );
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Artifact::forget
      ( service::Paths paths
      ) const -> service::Results
  {
    return _client.template call<detail::command::artifact::Forget>
      ( std::move (paths)
      );
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Wait::start
      ( service::Artifacts artifacts
      , service::wait::CorrelationID correlation_id
      , std::chrono::milliseconds timeout
      ) const -> std::future<service::Results>
  {
    return _client.template get_future<detail::command::wait::Start>
      ( detail::command::wait::make_start
        ( std::move (artifacts), std::move (correlation_id), timeout
        )
      );
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Wait::list
      (
      ) const -> std::vector<service::wait::Status>
  {
    return _client.template call<detail::command::wait::List>();
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Wait::cancel
      ( service::wait::ID id
      ) const -> service::wait::CancellationResult
  {
    return _client.template call<detail::command::wait::Cancel>
      ( std::move (id)
      );
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Artifact::status
      ( service::Paths paths
      ) const -> service::Results
  {
    return _client.template call<detail::command::artifact::Status>
      ( std::move (paths)
      );
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Artifact::list() const -> service::Results
  {
    return _client.template call<detail::command::artifact::List>();
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Service::finalize() const -> void
  {
    return _client.template call<detail::command::service::Finalize>();
  }

  template<rpc::is_protocol Protocol>
    auto Client<Protocol>::Service::abort() const -> void
  {
    return _client.template call<detail::command::service::Abort>();
  }
}
