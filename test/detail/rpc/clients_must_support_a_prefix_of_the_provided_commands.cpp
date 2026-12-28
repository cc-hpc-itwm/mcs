// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <asio/ip/tcp.hpp>
#include <asio/local/stream_protocol.hpp>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <mcs/rpc/Client.hpp>
#include <mcs/rpc/Concepts.hpp>
#include <mcs/rpc/Dispatcher.hpp>
#include <mcs/rpc/Provider.hpp>
#include <mcs/rpc/ScopedRunningIOContext.hpp>
#include <mcs/rpc/detail/make_handshake_data.hpp>
#include <mcs/rpc/error/HandshakeFailed.hpp>
#include <mcs/testing/require_exception.hpp>
#include <stdexcept>
#include <tuple>

namespace
{
  struct A { using Response = void; };
  struct B { using Response = void; };
  struct C { using Response = void; };

  struct Handler
  {
    constexpr auto operator() (A) const noexcept -> A::Response{}
    constexpr auto operator() (B) const noexcept -> B::Response{}
    constexpr auto operator() (C) const noexcept -> C::Response{}
  };

  template<mcs::rpc::is_protocol P, mcs::rpc::is_access_policy AP>
    struct ProtocolAndAccessPolicy
  {
    using Protocol = P;
    using AccessPolicy = AP;
  };

  using ProtocolsAndAccessPolicies = ::testing::Types
    < ProtocolAndAccessPolicy<asio::ip::tcp               , mcs::rpc::access_policy::Exclusive>
    , ProtocolAndAccessPolicy<asio::local::stream_protocol, mcs::rpc::access_policy::Exclusive>

    , ProtocolAndAccessPolicy<asio::ip::tcp               , mcs::rpc::access_policy::Sequential>
    , ProtocolAndAccessPolicy<asio::local::stream_protocol, mcs::rpc::access_policy::Sequential>

    , ProtocolAndAccessPolicy<asio::ip::tcp               , mcs::rpc::access_policy::Concurrent>
    , ProtocolAndAccessPolicy<asio::local::stream_protocol, mcs::rpc::access_policy::Concurrent>
    >;
  template<class> struct RPCClientT : public ::testing::Test{};
  TYPED_TEST_SUITE (RPCClientT, ProtocolsAndAccessPolicies);
}

TYPED_TEST ( RPCClientT
           , clients_must_support_a_prefix_of_the_provided_commands
           )
{
  using Protocol = typename TypeParam::Protocol;
  using AccessPolicy = typename TypeParam::AccessPolicy;

  auto io_context_provider
    { mcs::rpc::ScopedRunningIOContext
        {mcs::rpc::ScopedRunningIOContext::NumberOfThreads {1u}}
    };
  auto io_context_client
    { mcs::rpc::ScopedRunningIOContext
        {mcs::rpc::ScopedRunningIOContext::NumberOfThreads {1u}}
    };

  auto const provider
    { mcs::rpc::make_provider< Protocol
                        , mcs::rpc::Dispatcher<Handler, A, B, C>
                        > ({}, io_context_provider)
    };

  auto const make_client
    { [&]<typename... Commands>
        (
        ) -> mcs::rpc::Client<Protocol, AccessPolicy, Commands...>
      {
        return mcs::rpc::make_client
          < Protocol
          , mcs::rpc::Dispatcher<Handler, Commands...>
          , AccessPolicy
          >
          ( io_context_client, provider.local_endpoint()
          );
      }
    };

  auto const assert_fails
    { [&]<typename... Commands>() -> void
      {
        mcs::testing::require_exception
          ( [&]
            {
              std::ignore = make_client.template operator()<Commands...>();
            }
          , mcs::testing::assert_type_or_derived_type
              < mcs::rpc::error::HandshakeFailed
              >()
          , mcs::testing::assert_type_and_what<std::runtime_error>
            ( fmt::format
              ( "Not a prefix. Server: {}, Client: {}"
              , mcs::rpc::detail::make_handshake_data<A, B, C>()
              , mcs::rpc::detail::make_handshake_data<Commands...>()
              )
            )
          );
      }
    };

  std::ignore = make_client.template operator()<>();
  std::ignore = make_client.template operator()<A>();
  std::ignore = make_client.template operator()<A, B>();
  std::ignore = make_client.template operator()<A, B, C>();

  assert_fails.template operator()<B>();
  assert_fails.template operator()<C>();

  assert_fails.template operator()<A, C>();
  assert_fails.template operator()<B, A>();
  assert_fails.template operator()<B, C>();
  assert_fails.template operator()<C, A>();
  assert_fails.template operator()<C, B>();

  assert_fails.template operator()<A, C, B>();
  assert_fails.template operator()<B, A, C>();
  assert_fails.template operator()<B, C, A>();
  assert_fails.template operator()<C, A, B>();
  assert_fails.template operator()<C, B, A>();

  assert_fails.template operator()<A, B, C, A>();
  assert_fails.template operator()<A, B, C, B>();
  assert_fails.template operator()<A, B, C, C>();
}
