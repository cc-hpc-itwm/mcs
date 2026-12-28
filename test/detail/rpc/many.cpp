// Copyright (C) 2022-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <asio/ip/tcp.hpp>
#include <asio/local/stream_protocol.hpp>
#include <cstddef>
#include <future>
#include <gtest/gtest.h>
#include <iterator>
#include <limits>
#include <mcs/rpc/Client.hpp>
#include <mcs/rpc/Dispatcher.hpp>
#include <mcs/rpc/Provider.hpp>
#include <mcs/rpc/ScopedRunningIOContext.hpp>
#include <mcs/testing/random/Test.hpp>
#include <mcs/testing/random/value/integral.hpp>
#include <mcs/testing/syscall/getrlimit.hpp>
#include <mcs/testing/syscall/setrlimit.hpp>
#include <sys/resource.h>
#include <thread>
#include <vector>

namespace
{
  struct Handler
  {
    struct Inc { int value; using Response = int; };

    auto operator() (Inc i) noexcept -> Inc::Response
    {
      return++ i.value;
    }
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
  template<typename>
    struct RPCClientT : mcs::testing::random::Test
  {
    rlimit const _original
      { mcs::testing::syscall::getrlimit (RLIMIT_NOFILE)
      };
    rlim_t const _max_open_files
      { std::min (_original.rlim_cur, rlim_t {1024})
      };

    auto SetUp() -> void override
    {
      // Bound connection churn without weakening the descriptor-limit
      // test.
      if (_max_open_files < _original.rlim_cur)
      {
        mcs::testing::syscall::setrlimit
          ( RLIMIT_NOFILE
          , rlimit
            { .rlim_cur = _max_open_files
            , .rlim_max = _original.rlim_max
            }
          );
      }
    }

    auto TearDown() -> void override
    {
      if (_max_open_files < _original.rlim_cur)
      {
        mcs::testing::syscall::setrlimit (RLIMIT_NOFILE, _original);
      }
    }
  };
  TYPED_TEST_SUITE (RPCClientT, ProtocolsAndAccessPolicies);
}

TYPED_TEST ( RPCClientT
           , a_provider_can_be_used_by_more_clients_than_max_open_files
           )
{
  using Protocol = typename TypeParam::Protocol;
  using AccessPolicy = typename TypeParam::AccessPolicy;
  using Dispatcher = mcs::rpc::Dispatcher<Handler, Handler::Inc>;

  auto io_context_provider
    { mcs::rpc::ScopedRunningIOContext
        {mcs::rpc::ScopedRunningIOContext::NumberOfThreads {1u}}
    };
  auto io_context_client
    { mcs::rpc::ScopedRunningIOContext
        {mcs::rpc::ScopedRunningIOContext::NumberOfThreads {1u}}
    };

  auto const provider
    { mcs::rpc::make_provider<Protocol, Dispatcher> ({}, io_context_provider)
    };

  auto const num_threads
    { std::clamp (std::thread::hardware_concurrency(), 1u, 8u)
    };

  auto const values
    { std::invoke
      ( [&]
        {
          auto const N {this->_max_open_files + 1};
          auto _values {std::vector<int>{}};
          _values.reserve (N);

          std::generate_n
            ( std::back_inserter (_values)
            , N
            , mcs::testing::random::value<int>
              { std::numeric_limits<int>::min()
              , std::numeric_limits<int>::max() - 1
              }
            );

          return _values;
        }
      )
    };

  auto errors {std::vector<std::future<int>>{}};
  errors.reserve (num_threads);

  for (auto t {0u}; t < num_threads; ++t)
  {
    errors.emplace_back
      ( std::async
        ( std::launch::async
        , [&, t]
          {
            auto e {0};

            for (std::size_t i {t}; i < values.size(); i += num_threads)
            {
              auto const client
                { mcs::rpc::make_client<Protocol, Dispatcher, AccessPolicy>
                  ( io_context_client
                  , provider.local_endpoint()
                  )
                };

              auto const value {values[i]};

              if (client (Handler::Inc {value}) != value + 1)
              {
                ++e;
              }
            }

            return e;
          }
        )
      );
  }

  for (auto& error : errors)
  {
    ASSERT_EQ (error.get(), 0);
  }
}
