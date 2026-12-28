// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <asio/local/stream_protocol.hpp>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fmt/format.h>
#include <future>
#include <gtest/gtest.h>
#include <mcs/rpc/Provider.hpp>
#include <mcs/rpc/ScopedRunningIOContext.hpp>
#include <mcs/serialization/IArchive.hpp>
#include <mcs/serialization/OArchive.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/testing/RPC/ProtocolState.hpp>
#include <mcs/testing/UniqTemporaryDirectory.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/artifact/State.hpp>
#include <mcs/tiered_storage/control/Client.hpp>
#include <mcs/tiered_storage/control/Provider.hpp>
#include <mcs/tiered_storage/control/error/ProtocolVersionMismatch.hpp>
#include <mcs/util/ASIO/Connectable.hpp>
#include <mcs/util/FMT/write_file.hpp>
#include <mcs/util/read_file.hpp>
#include <memory>
#include <string>
#include <thread>
#include <tuple>
#include <type_traits>
#include <variant>

namespace
{
  using mcs::tiered_storage::service::wait::CorrelationID;
  using Protocol = asio::local::stream_protocol;

  [[nodiscard]] auto mismatched_version
    (
    ) -> mcs::tiered_storage::control::protocol::Version
  {
    using mcs::tiered_storage::control::protocol::Version;

    auto const output {mcs::serialization::OArchive {std::uint64_t {0}}};
    auto const bytes {output.bytes()};
    auto input {mcs::serialization::IArchive {bytes}};

    return mcs::serialization::load<Version> (input);
  }

  template<typename Expected>
    [[nodiscard]] auto is_state
      ( mcs::tiered_storage::artifact::State const& state
      ) -> bool
  {
    return state.visit
      ( [] (auto const& value) noexcept
        {
          return std::is_same_v<Expected, std::decay_t<decltype (value)>>;
        }
      );
  }

  struct VersionMismatchHandler : mcs::tiered_storage::control::detail::Handler
  {
    using Handler::Handler;
    using Handler::operator();

    [[nodiscard]] auto operator()
      ( mcs::tiered_storage::control::detail::command::Version
      ) -> mcs::tiered_storage::control::protocol::Version
    {
      return mismatched_version();
    }
  };

  template<typename Expected>
    [[nodiscard]] auto get_if
      ( mcs::tiered_storage::service::Result const& outcome
      ) -> Expected const*
  {
    return outcome.visit
      ( [] (auto const& value) noexcept -> Expected const*
        {
          if constexpr
             ( std::is_same_v<Expected, std::decay_t<decltype (value)>>
             )
          {
            return &value;
          }

          return nullptr;
        }
      );
  }

  TEST (TieredStorageControl, rejects_protocol_version_mismatch)
  {
    using mcs::tiered_storage::control::protocol::Version;
    using mcs::tiered_storage::control::error::ProtocolVersionMismatch;
    using mcs::tiered_storage::configuration::Backing;
    using mcs::tiered_storage::configuration::Mountpoint;

    using Dispatcher = mcs::rpc::Dispatcher
      < VersionMismatchHandler
      , mcs::tiered_storage::control::detail::command::Version
      , mcs::tiered_storage::control::detail::command::artifact::Evict
      , mcs::tiered_storage::control::detail::command::artifact::Forget
      , mcs::tiered_storage::control::detail::command::artifact::List
      , mcs::tiered_storage::control::detail::command::artifact::Produced
      , mcs::tiered_storage::control::detail::command::artifact::Status
      , mcs::tiered_storage::control::detail::command::service::Abort
      , mcs::tiered_storage::control::detail::command::service::Finalize
      , mcs::tiered_storage::control::detail::command::wait::Cancel
      , mcs::tiered_storage::control::detail::command::wait::List
      , mcs::tiered_storage::control::detail::command::wait::Start
      >;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"TieredStorageVersionMismatch"}
      };

    auto const mount {temporary.path() / "mount"};
    auto const backing {temporary.path() / "backing"};
    std::filesystem::create_directories (mount);
    std::filesystem::create_directories (backing);

    auto service
      { mcs::tiered_storage::Service
        { mcs::tiered_storage::Configuration
          { Mountpoint {mount}
          , Backing {backing}
          }
        }
      };

    auto context
      { mcs::rpc::ScopedRunningIOContext
        { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {2U}
        }
      };

    auto protocol
      { mcs::testing::RPC::ProtocolState<Protocol> {"version-mismatch"}
      };
    auto provider
      { mcs::rpc::Provider
        < Protocol
        , Dispatcher
        , mcs::util::not_null<mcs::tiered_storage::Service>
        >
        { protocol.local_endpoint()
        , context
        , std::addressof (service)
        }
      };

    auto const expected {Version{}};
    auto const current {mismatched_version()};

    mcs::testing::require_exception
      ( [&]
        {
          auto client
            { mcs::tiered_storage::control::Client<Protocol>
              { context
              , mcs::util::ASIO::make_connectable (provider.local_endpoint())
              }
            };
        }
      , mcs::testing::Assert<ProtocolVersionMismatch>
        { [&] (auto const& error)
          {
            EXPECT_EQ (error.expected(), expected);
            EXPECT_EQ (error.current(), current);
            EXPECT_EQ
              ( std::string {error.what()}
              , fmt::format
                ( "tiered storage protocol version mismatch: "
                  "expected '{}', current '{}'"
                , expected
                , current
                )
              );
          }
        }
      );
  }

  TEST (TieredStorageControl, concurrent_calls_complete_out_of_request_order)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::configuration::Backing;
    using mcs::tiered_storage::configuration::Mountpoint;
    using mcs::tiered_storage::service::result::TimedOut;
    using mcs::tiered_storage::service::result::Unavailable;
    using mcs::tiered_storage::service::result::Unknown;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"TieredStorageConcurrent"}
      };

    auto const mount {temporary.path() / "mount"};
    auto const backing {temporary.path() / "backing"};
    std::filesystem::create_directories (mount);
    std::filesystem::create_directories (backing);

    auto service
      { mcs::tiered_storage::Service
        { mcs::tiered_storage::Configuration
          { Mountpoint {mount}
          , Backing {backing}
          }
        }
      };

    auto context
      { mcs::rpc::ScopedRunningIOContext
        { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {2U}
        }
      };
    auto protocol
      { mcs::testing::RPC::ProtocolState<Protocol> {"concurrent-control"}
      };
    auto provider
      { mcs::tiered_storage::control::Provider<Protocol>
        { context
        , protocol.local_endpoint()
        , std::addressof (service)
        }
      };

    auto client
      { mcs::tiered_storage::control::Client<Protocol>
        { context
        , mcs::util::ASIO::make_connectable (provider.local_endpoint())
        }
      };

    auto const copy {client};
    auto const first {Path {mount / "first"}};
    auto const second {Path {mount / "second"}};
    auto const persistence {Persistence {Persistent{}}};

    using mcs::tiered_storage::service::wait::Requested;

    auto pending
      { client.wait().start
        ( {{first, persistence}}
        , CorrelationID {"42"}
        , std::chrono::seconds {10}
        )
      };

    auto later
      { copy.wait().start
        ( {{second, persistence}}
        , CorrelationID {"default"}
        , std::chrono::milliseconds {0}
        )
      };
    ASSERT_EQ
      ( later.wait_for (std::chrono::seconds {5})
      , std::future_status::ready
      );
    auto const later_results {later.get()};

    ASSERT_EQ (later_results.size(), 1UL);
    EXPECT_NE
      ( get_if<TimedOut> (later_results.at (second))
      , nullptr
      ) << fmt::format ("{}", later_results.at (second))
      ;
    EXPECT_EQ
      ( pending.wait_for (std::chrono::milliseconds {0})
      , std::future_status::timeout
      );

    auto const statuses {client.artifact().status ({second})};
    ASSERT_EQ (statuses.size(), 1UL);
    EXPECT_NE
      ( get_if<Unknown> (statuses.at (second))
      , nullptr
      ) << fmt::format ("{}", statuses.at (second))
      ;
    EXPECT_EQ
      ( pending.wait_for (std::chrono::milliseconds {0})
      , std::future_status::timeout
      );

    auto waits {copy.wait().list()};
    auto const deadline
      { std::chrono::steady_clock::now() + std::chrono::seconds {5}
      };

    while (waits.empty() && std::chrono::steady_clock::now() < deadline)
    {
      std::this_thread::sleep_for (std::chrono::milliseconds {1});

      waits = copy.wait().list();
    }

    ASSERT_EQ (waits.size(), 1UL);
    auto const& wait {waits.front()};

    EXPECT_EQ (wait.correlation_id().value(), "42");
    EXPECT_EQ (wait.timeout(), std::chrono::seconds {10});
    EXPECT_TRUE (wait.pending().contains (first));

    auto const requested {copy.wait().cancel (wait.id())};
    EXPECT_NE (std::get_if<Requested> (&requested), nullptr);
    ASSERT_EQ
      ( pending.wait_for (std::chrono::seconds {5})
      , std::future_status::ready
      );

    auto const results {pending.get()};
    ASSERT_EQ (results.size(), 1UL);

    auto const unavailable {get_if<Unavailable> (results.at (first))};
    ASSERT_NE (unavailable, nullptr) << fmt::format ("{}", results.at (first));
    EXPECT_EQ (unavailable->type(), "wait_cancelled");
    EXPECT_TRUE (client.wait().list().empty());
    EXPECT_EQ (unavailable->reason(), "wait was cancelled");
  }

  TEST (TieredStorageControl, lifecycle_roundtrip_over_unix_socket)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::configuration::Backing;
    using mcs::tiered_storage::configuration::Mountpoint;

    auto const temporary
      { mcs::testing::UniqTemporaryDirectory {"TieredStorageControl"}
      };

    auto const mount {temporary.path() / "mount"};
    auto const backing {temporary.path() / "backing"};
    std::filesystem::create_directories (mount);
    std::filesystem::create_directories (backing);

    auto service
      { mcs::tiered_storage::Service
        { mcs::tiered_storage::Configuration
          { Mountpoint {mount}
          , Backing {backing}
          }
        }
      };

    auto context
      { mcs::rpc::ScopedRunningIOContext
        { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {2U}
        }
      };
    auto protocol
      { mcs::testing::RPC::ProtocolState<Protocol> {"tiered-storage"}
      };
    auto provider
      { mcs::tiered_storage::control::Provider<Protocol>
        { context
        , protocol.local_endpoint()
        , std::addressof (service)
        }
      };

    auto client
      { mcs::tiered_storage::control::Client<Protocol>
        { context
        , mcs::util::ASIO::make_connectable (provider.local_endpoint())
        }
      };

    auto const endpoint_status
      { std::filesystem::status (protocol.local_endpoint().path())
      };
    EXPECT_EQ
      ( endpoint_status.permissions() & std::filesystem::perms::all
      , std::filesystem::perms::owner_read
        | std::filesystem::perms::owner_write
      );

    auto const empty_catalog {client.artifact().list()};
    EXPECT_TRUE (empty_catalog.success());
    EXPECT_EQ (empty_catalog.size(), 0UL);

    auto pending
      { client.wait().start
        ( { {Path {mount / "pending"}, Persistence {Persistent{}}}
          }
        , CorrelationID {"default"}
        , std::chrono::milliseconds {250}
        )
      };
    EXPECT_EQ (pending.wait_for (std::chrono::milliseconds {0})
      , std::future_status::timeout
      );

    auto const pending_results {pending.get()};
    auto const pending_path {Path {mount / "pending"}};
    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::TimedOut>
          ( pending_results.at (pending_path)
          )
      , nullptr
      )
      << pending_path.path() << ": "
      << fmt::format ("{}", pending_results.at (pending_path))
      ;

    std::ignore = mcs::util::FMT::write_file (mount / "artifact", "data");
    std::ignore = mcs::util::FMT::write_file (mount / "second", "more data");

    auto const first {Path {mount / "artifact"}};
    auto const second {Path {mount / "second"}};
    auto const produced
      { client.artifact().produced
        ( { {first, Persistence {Persistent{}}}
          , {second, Persistence {Persistent{}}}
          }
        )
      };
    EXPECT_EQ (produced.size(), 2UL);

    auto const produced_status
      { get_if<mcs::tiered_storage::service::result::Status>
          ( produced.at (first)
          )
      };

    ASSERT_NE (produced_status, nullptr)
      << first.path() << ": "
      << fmt::format ("{}", produced.at (first))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::LocalDirty>
          ( produced_status->state()
          )
      ) << fmt::format ("actual state: {}", produced_status->state())
      ;

    client.service().finalize();

    auto const statuses {client.artifact().status ({first, second})};
    auto const status
      { get_if<mcs::tiered_storage::service::result::Status>
          ( statuses.at (first)
          )
      };

    ASSERT_NE (status, nullptr)
      << first.path() << ": "
      << fmt::format ("{}", statuses.at (first))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
          ( status->state()
          )
      ) << fmt::format ("actual state: {}", status->state())
      ;

    auto const evicted {client.artifact().evict ({first, second})};
    EXPECT_EQ (evicted.size(), 2UL);

    auto const remote
      { get_if<mcs::tiered_storage::service::result::Status>
          ( evicted.at (first)
          )
      };

    ASSERT_NE (remote, nullptr)
      << first.path() << ": "
      << fmt::format ("{}", evicted.at (first))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::BackingOnly>
          ( remote->state()
          )
      ) << fmt::format ("actual state: {}", remote->state())
      ;

    EXPECT_FALSE (std::filesystem::exists (mount / "artifact"));
    EXPECT_TRUE (std::filesystem::exists (backing / "artifact"));

    auto restored
      { client.wait().start
        ( { {first, Persistence {Persistent{}}}
          , {second, Persistence {Persistent{}}}
          }
        , CorrelationID {"default"}
        , std::chrono::seconds {5}
        )
      };

    auto const restored_results {restored.get()};
    auto const local
      { get_if<mcs::tiered_storage::service::result::Status>
          ( restored_results.at (first)
          )
      };

    ASSERT_NE (local, nullptr)
      << first.path() << ": "
      << fmt::format ("{}", restored_results.at (first))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
          ( local->state()
          )
      ) << fmt::format ("actual state: {}", local->state())
      ;

    EXPECT_EQ (mcs::util::read_file (mount / "artifact"), "data");

    auto const forgotten {client.artifact().forget ({first, second})};
    ASSERT_TRUE (forgotten.success());
    EXPECT_EQ (forgotten.size(), 2UL);

    auto const released
      { get_if<mcs::tiered_storage::service::result::Status>
          ( forgotten.at (first)
          )
      };
    ASSERT_NE (released, nullptr);

    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::Released>
          ( released->state()
          )
      );
    EXPECT_FALSE (std::filesystem::exists (mount / "artifact"));
    EXPECT_FALSE (std::filesystem::exists (backing / "artifact"));

    auto const catalog {client.artifact().list()};
    ASSERT_TRUE (catalog.success());
    ASSERT_EQ (catalog.size(), 2UL);

    auto const listed
      { get_if<mcs::tiered_storage::service::result::Status>
          (catalog.at (first))
      };
    ASSERT_NE (listed, nullptr);
    EXPECT_EQ (listed->path(), first);
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::Released>
          (listed->state())
      );
  }
}
