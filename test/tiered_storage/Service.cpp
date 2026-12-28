// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <asio/co_spawn.hpp>
#include <asio/io_context.hpp>
#include <asio/steady_timer.hpp>
#include <asio/use_future.hpp>
#include <atomic>
#include <barrier>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cstdarg>
#include <cstddef>
#include <exception>
#include <fcntl.h>
#include <filesystem>
#include <fmt/format.h>
#include <functional>
#include <future>
#include <gtest/gtest.h>
#include <iterator>
#include <linux/fs.h>
#include <mcs/nonstd/scope/exit.hpp>
#include <mcs/testing/UniqTemporaryDirectory.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/artifact/State.hpp>
#include <mcs/tiered_storage/configuration/Backing.hpp>
#include <mcs/tiered_storage/configuration/Mountpoint.hpp>
#include <mcs/tiered_storage/service/batch/error/MustNotContainDuplicates.hpp>
#include <mcs/tiered_storage/service/error/conflict/Artifact.hpp>
#include <mcs/tiered_storage/service/error/conflict/Exists.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Code.hpp>
#include <mcs/tiered_storage/service/error/failed/Unbacked.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Read.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Remove.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Write.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Aborted.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Artifact.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Persistence.hpp>
#include <mcs/util/AbsolutePath.hpp>
#include <mcs/util/FMT/write_file.hpp>
#include <mcs/util/NonExistingPath.hpp>
#include <mcs/util/TemporaryDirectory.hpp>
#include <mcs/util/overloaded.hpp>
#include <mcs/util/read_file.hpp>
#include <mcs/util/syscall/Error.hpp>
#include <mcs/util/syscall/access.hpp>
#include <mcs/util/syscall/close.hpp>
#include <mcs/util/syscall/fstat.hpp>
#include <mcs/util/syscall/fstatat.hpp>
#include <mcs/util/syscall/getpid.hpp>
#include <mcs/util/syscall/open.hpp>
#include <mcs/util/syscall/renameat2.hpp>
#include <mutex>
#include <optional>
#include <ostream>
#include <ranges>
#include <stdexcept>
#include <stop_token>
#include <string>
#include <string_view>
#include <sys/stat.h>
#include <sys/types.h>
#include <system_error>
#include <thread>
#include <tuple>
#include <type_traits>
#include <unistd.h>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace
{
  [[nodiscard]] auto same_persistence
    ( mcs::tiered_storage::artifact::Persistence const& left
    , mcs::tiered_storage::artifact::Persistence const& right
    ) -> bool
  {
    return left.visit
      ( [&] (auto const& expected)
        {
          using Expected = std::decay_t<decltype (expected)>;

          return right.visit
            ( [] (auto const& actual) noexcept
              {
                return std::is_same_v
                  < Expected
                  , std::decay_t<decltype (actual)>
                  >;
              }
            );
        }
      );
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

  struct ReadGate;
  std::atomic<ReadGate*> active_read_gate {nullptr};
  std::atomic<bool> fail_next_fchmod {false};
  std::atomic<bool> fail_next_truncate {false};
  std::atomic<bool> skip_next_fchmod {false};
  std::atomic<bool> no_rename_noreplace {false};
  std::atomic<std::size_t> rename_noreplace_attempts {0UL};
  std::atomic<std::errc> anonymous_open_error {std::errc{}};
  std::atomic<std::errc> named_link_error {std::errc{}};
  std::atomic<int> removals_until_failure {0};
  std::atomic<bool> fail_staging_removal {false};
  std::atomic<bool> count_payload {false};
  std::atomic<std::size_t> payload_bytes {0};

  [[nodiscard]] auto require_named_staging() noexcept -> auto
  {
    auto const previous
      { anonymous_open_error.exchange (std::errc::operation_not_supported)
      };

    return mcs::nonstd::make_scope_exit
      ( [previous]() noexcept
        {
          anonymous_open_error.store (previous);
        }
      );
  }

  struct NamedPublication
  {
    NamedPublication() noexcept
    {
      rename_noreplace_attempts.store (0);
      no_rename_noreplace.store (true);
      anonymous_open_error.store (std::errc::operation_not_supported);
      payload_bytes.store (0);
      count_payload.store (true);
    }

    NamedPublication (NamedPublication const&) = delete;
    NamedPublication (NamedPublication&&) = delete;
    auto operator= (NamedPublication const&) -> NamedPublication& = delete;
    auto operator= (NamedPublication&&) -> NamedPublication& = delete;

    ~NamedPublication() noexcept
    {
      count_payload.store (false);
      named_link_error.store (std::errc{});
      anonymous_open_error.store (std::errc{});
      no_rename_noreplace.store (false);
      rename_noreplace_attempts.store (0);
      fail_staging_removal.store (false);
    }
  };

  struct ReadGate
  {
    ReadGate (ReadGate const&) = delete;
    auto operator= (ReadGate const&) -> ReadGate& = delete;
    ReadGate (ReadGate&&) = delete;
    auto operator= (ReadGate&&) -> ReadGate& = delete;

    ReadGate() noexcept
    {
      active_read_gate.store (this);
    }

    ~ReadGate() noexcept
    {
      active_read_gate.store (nullptr);
    }

    auto block() -> void
    {
      auto lock {std::unique_lock {_mutex}};

      _entered = true;
      _condition.notify_all();
      _condition.wait
        ( lock
        , [&]() noexcept
          {
            return _released;
          }
        );
    }

    [[nodiscard]] auto wait_until_entered() -> bool
    {
      auto lock {std::unique_lock {_mutex}};

      return _condition.wait_for
        ( lock
        , std::chrono::seconds {5}
        , [&]() noexcept
          {
            return _entered;
          }
        );
    }

    auto release() noexcept -> void
    {
      auto const lock {std::scoped_lock {_mutex}};

      _released = true;
      _condition.notify_all();
    }

  private:
    std::mutex _mutex;
    std::condition_variable _condition;
    bool _entered {false};
    bool _released {false};
  };
}

extern "C"
{
  auto real_renameat2 (int, char const*, int, char const*, unsigned int)
    -> void __asm__ ("__real__ZN3mcs4util7syscall9renameat2EiPKciS3_j");
  auto wrapped_renameat2 (int, char const*, int, char const*, unsigned int)
    -> void __asm__ ("__wrap__ZN3mcs4util7syscall9renameat2EiPKciS3_j");
  [[nodiscard]] auto real_fchmod (int, mode_t) -> int
    __asm__ ("__real_fchmod");
  [[nodiscard]] auto wrapped_fchmod (int, mode_t) -> int
    __asm__ ("__wrap_fchmod");
  [[nodiscard]] auto real_ftruncate (int, off_t) -> int
    __asm__ ("__real_ftruncate");
  [[nodiscard]] auto wrapped_ftruncate (int, off_t) -> int
    __asm__ ("__wrap_ftruncate");
  [[nodiscard]] auto real_linkat (int, char const*, int, char const*, int)
    -> int __asm__ ("__real_linkat");
  [[nodiscard]] auto wrapped_linkat (int, char const*, int, char const*, int)
    -> int __asm__ ("__wrap_linkat");
  [[nodiscard]] auto real_openat (int, char const*, int, ...) -> int
    __asm__ ("__real_openat");
  [[nodiscard]] auto wrapped_openat (int, char const*, int, ...) -> int
    __asm__ ("__wrap_openat");
  [[nodiscard]] auto real_unlinkat (int, char const*, int) -> int
    __asm__ ("__real_unlinkat");
  [[nodiscard]] auto wrapped_unlinkat (int, char const*, int) -> int
    __asm__ ("__wrap_unlinkat");
  [[nodiscard]] auto real_read (int, void*, std::size_t) -> ssize_t
    __asm__ ("__real_read");
  [[nodiscard]] auto wrapped_read (int, void*, std::size_t) -> ssize_t
    __asm__ ("__wrap_read");
}

extern "C" auto wrapped_renameat2
  ( int source_directory
  , char const* source
  , int destination_directory
  , char const* destination
  , unsigned int flags
  ) -> void
{
  if (flags == RENAME_NOREPLACE)
  {
    rename_noreplace_attempts.fetch_add (1UL);
  }

  if (flags == RENAME_NOREPLACE && no_rename_noreplace.load())
  {
    try
    {
      throw std::system_error {EINVAL, std::system_category()};
    }
    catch (std::system_error const&)
    {
      std::throw_with_nested (mcs::util::syscall::Error {"renameat2"});
    }
  }
  real_renameat2
    ( source_directory
    , source
    , destination_directory
    , destination
    , flags
    );
}

extern "C" auto wrapped_fchmod (int descriptor, mode_t mode) -> int
{
  if (fail_next_fchmod.exchange (false))
  {
    errno = EPERM;

    return -1;
  }

  if (skip_next_fchmod.exchange (false))
  {
    return 0;
  }

  return real_fchmod (descriptor, mode);
}

extern "C" auto wrapped_ftruncate (int descriptor, off_t length) -> int
{
  if (fail_next_truncate.exchange (false))
  {
    errno = EFBIG;

    return -1;
  }

  return real_ftruncate (descriptor, length);
}

extern "C" auto wrapped_linkat
  ( int source_directory
  , char const* source
  , int destination_directory
  , char const* destination
  , int flags
  ) -> int
{
  auto const prefix {std::string_view {"/proc/self/fd/"}};
  auto const path {std::string_view {source}};
  if ( auto const error {named_link_error.load()}
     ; error != std::errc{} && !path.starts_with (prefix)
     )
  {
    errno = static_cast<int> (error);

    return -1;
  }

  if (no_rename_noreplace.load() && path.starts_with (prefix))
  {
    auto descriptor {-1};
    auto const parsed
      { std::from_chars (source + prefix.size(), path.end(), descriptor)
      };

    if (parsed.ec != std::errc{} || parsed.ptr != path.end())
    {
      errno = ENOENT;

      return -1;
    }

    // Simulate a filesystem requiring a writable anonymous-file handle.
    auto const open_flags {::fcntl (descriptor, F_GETFL)};

    if (  open_flags == -1
       || (open_flags & O_PATH) != 0
       || (open_flags & O_ACCMODE) == O_RDONLY
       )
    {
      errno = ENOENT;

      return -1;
    }
  }

  return real_linkat
    ( source_directory
    , source
    , destination_directory
    , destination
    , flags
    );
}

extern "C" auto wrapped_openat
  (int directory, char const* path, int flags, ...) -> int
{
  if ( auto const error {anonymous_open_error.load()}
     ; error != std::errc{} && (flags & O_TMPFILE) == O_TMPFILE
     )
  {
    errno = static_cast<int> (error);

    return -1;
  }

  if ((flags & O_CREAT) != 0 || (flags & O_TMPFILE) == O_TMPFILE)
  {
    va_list arguments {};
    va_start (arguments, flags);

    auto const mode {va_arg (arguments, mode_t)};
    va_end (arguments);

    return real_openat (directory, path, flags, mode);
  }

  return real_openat (directory, path, flags);
}

extern "C" auto wrapped_unlinkat
  (int directory, char const* path, int flags) -> int
{
  auto const name {std::string_view {path}};
  if (  (  name == "data"
        && removals_until_failure.load() > 0
        && removals_until_failure.fetch_sub (1) == 1
        )
     || (  name.starts_with (".mcs-staging-")
        && fail_staging_removal.load())
        )
  {
    errno = EACCES;

    return -1;
  }

  return real_unlinkat (directory, path, flags);
}

extern "C" auto wrapped_read
  ( int descriptor
  , void* buffer
  , std::size_t length
  ) -> ssize_t
{
  if (active_read_gate.load())
  {
    auto const information {mcs::util::syscall::fstat (descriptor)};

    if (S_ISREG (information.st_mode))
    {
      if (auto const gate {active_read_gate.exchange (nullptr)})
      {
        gate->block();
      }
    }
  }

  auto const result {real_read (descriptor, buffer, length)};
  if (  result > 0
     && count_payload.load()
     && S_ISREG (mcs::util::syscall::fstat (descriptor).st_mode)
     )
  {
    payload_bytes.fetch_add (static_cast<std::size_t> (result));
  }

  return result;
}

namespace
{
  using mcs::tiered_storage::Configuration;
  using mcs::tiered_storage::Service;
  using mcs::tiered_storage::configuration::Backing;
  using mcs::tiered_storage::configuration::Mountpoint;
  using mcs::tiered_storage::service::wait::CorrelationID;
  using mcs::util::read_file;
  using QueueConfiguration
    = mcs::tiered_storage::configuration::work_queue::Configuration
    ;
  using NumberOfThreadsMustBePositive
    = mcs::tiered_storage::configuration::work_queue::NumberOfThreads::Error::MustBePositive
    ;
  using NumberOfThreads
    = mcs::tiered_storage::configuration::work_queue::NumberOfThreads
    ;
  using CapacityMustBePositive
    = mcs::tiered_storage::configuration::work_queue::Capacity::Error::MustBePositive
    ;
  using Capacity
    = mcs::tiered_storage::configuration::work_queue::Capacity
    ;

  template<typename Expected, typename Visitable>
    [[nodiscard]] auto get_if
      ( Visitable const& outcome
      ) -> Expected const*
  {
    return outcome.visit
      ( [] (auto const& value) noexcept -> Expected const*
        {
          if constexpr
            ( std::is_same_v
                < Expected
                , std::decay_t<decltype (value)>
                >
            )
          {
            return &value;
          }

          return nullptr;
        }
      );
  }

  [[nodiscard]] auto wait_for_artifacts
    ( Service& service
    , mcs::tiered_storage::service::Artifacts artifacts
    , std::chrono::milliseconds timeout
    ) -> mcs::tiered_storage::service::Results
  {
    auto context {asio::io_context{}};
    auto future
      { asio::co_spawn
          ( context
          , service.wait (artifacts, CorrelationID {"default"}, timeout)
          , asio::use_future
          )
      };

    std::ignore = context.run();

    return future.get();
  }

  auto write
    ( std::filesystem::path const& path
    , std::string const& content
    ) -> void
  {
    std::filesystem::create_directories (path.parent_path());

    std::ignore = mcs::util::FMT::write_file (path, "{}", content);
  }

  struct TieredStorageService : ::testing::Test
  {
    TieredStorageService()
    {
      std::filesystem::create_directories (_mount);
      std::filesystem::create_directories (_backing);
    }

    [[nodiscard]] auto mountpoint() const noexcept -> std::filesystem::path const&
    {
      return _mount;
    }

    [[nodiscard]] auto backing() const noexcept -> std::filesystem::path const&
    {
      return _backing;
    }

    [[nodiscard]] auto temporary_path() const -> std::filesystem::path
    {
      return _temporary.path();
    }

  private:
    mcs::testing::UniqTemporaryDirectory _temporary {"TieredStorageService"};
    std::filesystem::path _mount {_temporary.path() / "mount"};
    std::filesystem::path _backing {_temporary.path() / "backing"};
  };

  TEST_F (TieredStorageService, finalize_after_abort_throws_typed_error)
  {
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    service.abort();

    mcs::testing::require_exception
      ( [&]
        {
          service.finalize();
        }
      , mcs::testing::assert_type_and_what
          < mcs::tiered_storage::service::error::unavailable::Aborted
          > ("service was aborted")
      );
  }

  TEST_F (TieredStorageService, abort_completes_unpublished_waits)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    using mcs::tiered_storage::service::result::Unavailable;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto context {asio::io_context{}};

    auto const location {artifact::Path {mountpoint() / "unpublished"}};
    auto const artifacts
      { mcs::tiered_storage::service::Artifacts
        {{{location, artifact::Persistence
          {artifact::persistence::Persistent{}}}}}
      };

    auto future
      { asio::co_spawn
        ( context
        , service.wait
          ( artifacts
          , CorrelationID {"default"}
          , std::chrono::seconds {1}
          )
        , asio::use_future
        )
      };

    while (context.poll() > 0)
    {
    }

    service.abort();

    while (context.poll() > 0)
    {
    }

    auto const completed {future.wait_for (std::chrono::milliseconds {0})};

    std::ignore = context.run();

    auto const results {future.get()};

    EXPECT_EQ (completed, std::future_status::ready);
    auto const unavailable {get_if<Unavailable> (results.at (location))};
    ASSERT_NE (unavailable, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_EQ (unavailable->type(), "service_aborted");
    EXPECT_EQ (unavailable->reason(), "service was aborted");
  }

  TEST_F (TieredStorageService, full_import_queue_preserves_wait_deadlines)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    using mcs::tiered_storage::service::Artifacts;
    using mcs::tiered_storage::service::Results;
    using mcs::tiered_storage::service::result::Status;
    using mcs::tiered_storage::service::result::TimedOut;

    write (backing() / "first", "first artifact");
    write (backing() / "second", "second artifact");
    write (backing() / "third", "third artifact");

    auto gate {ReadGate{}};

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .import_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {1UL}
                , .capacity = Capacity {1UL}
                }
            }
          }
        }
      };

    auto context {asio::io_context{}};

    auto const first {artifact::Path {mountpoint() / "first"}};
    auto const second {artifact::Path {mountpoint() / "second"}};
    auto const third {artifact::Path {mountpoint() / "third"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };

    auto const first_request {Artifacts {{{first, persistence}}}};
    auto const second_request {Artifacts {{{second, persistence}}}};
    auto const third_request {Artifacts {{{third, persistence}}}};

    auto waits {std::vector<std::future<Results>>{}};
    auto runners {std::vector<std::future<void>>{}};
    auto heartbeat_done {std::promise<void>{}};

    auto heartbeat_result {heartbeat_done.get_future()};
    auto heartbeat {asio::steady_timer {context}};

    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();

            std::ranges::for_each
              ( runners
              , [] (auto& runner)
                {
                  if (runner.valid())
                  {
                    runner.wait();
                  }
                }
              );

            std::ignore = context.run();
          }
        )
      };

    waits.emplace_back
      ( asio::co_spawn
        ( context
        , service.wait
          ( first_request
          , CorrelationID {"default"}
          , std::chrono::seconds {10}
          )
        , asio::use_future
        )
      );

    while (context.poll() > 0)
    {
    }

    ASSERT_TRUE (gate.wait_until_entered())
      << "Import worker did not reach the read gate for " << first.path()
      ;

    waits.emplace_back
      ( asio::co_spawn
        ( context
        , service.wait
          ( second_request
          , CorrelationID {"default"}
          , std::chrono::milliseconds {0}
          )
        , asio::use_future
        )
      );

    while (context.poll() > 0)
    {
    }

    ASSERT_EQ
      ( waits.at (1).wait_for (std::chrono::milliseconds {0})
      , std::future_status::ready
      );

    auto const queued {waits.at (1).get()};

    ASSERT_NE (get_if<TimedOut> (queued.at (second)), nullptr)
      << second.path() << ": "
      << fmt::format ("{}", queued.at (second))
      ;

    waits.emplace_back
      ( asio::co_spawn
        ( context
        , service.wait
          ( third_request
          , CorrelationID {"default"}
          , std::chrono::milliseconds {20}
          )
        , asio::use_future
        )
      );

    heartbeat.expires_after (std::chrono::milliseconds {40});
    heartbeat.async_wait
      ( [&] (asio::error_code const&)
        {
          heartbeat_done.set_value();
        }
      );

    runners.emplace_back
      ( std::async
        ( std::launch::async
        , [&]
          {
            std::ignore = context.run();
          }
        )
      );

    EXPECT_EQ
      ( waits.at (2).wait_for (std::chrono::seconds {2})
      , std::future_status::ready
      );
    EXPECT_EQ
      ( heartbeat_result.wait_for (std::chrono::seconds {2})
      , std::future_status::ready
      );

    gate.release();

    runners.front().get();
    runners.clear();

    auto const restored {waits.front().get()};
    auto const timed_out {waits.at (2).get()};

    EXPECT_NE (get_if<Status> (restored.at (first)), nullptr)
      << first.path() << ": "
      << fmt::format ("{}", restored.at (first))
      ;
    EXPECT_NE (get_if<TimedOut> (timed_out.at (third)), nullptr)
      << third.path() << ": "
      << fmt::format ("{}", timed_out.at (third))
      ;

    service.finalize();
  }

  TEST_F (TieredStorageService, concurrent_aborts_join_running_transfers)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    using mcs::tiered_storage::service::Artifacts;
    write (backing() / "remote", "remote artifact");
    write (backing() / "queued", "queued artifact");

    auto gate {ReadGate{}};

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .import_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {1UL}
                , .capacity = Capacity {1UL}
                }
            }
          }
        }
      };

    auto context {asio::io_context{}};
    auto const location {artifact::Path {mountpoint() / "remote"}};
    auto const artifacts
      { mcs::tiered_storage::service::Artifacts
        { { { location
            , artifact::Persistence {artifact::persistence::Persistent{}}
            }
          }
        }
      };

    auto waiting
      { asio::co_spawn
        ( context
        , service.wait
          ( artifacts
          , CorrelationID {"default"}
          , std::chrono::seconds {10}
          )
        , asio::use_future
        )
      };

    auto aborts {std::vector<std::future<void>>{}};

    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();

            std::ranges::for_each
              ( aborts
              , [] (auto& operation)
                {
                  if (operation.valid())
                  {
                    operation.wait();
                  }
                }
              );

            std::ignore = context.run();
          }
        )
      };

    std::ignore = context.poll();

    ASSERT_TRUE (gate.wait_until_entered())
      << "Import worker did not reach the read gate"
      ;

    auto const queued_location {artifact::Path {mountpoint() / "queued"}};
    auto const queued
      { wait_for_artifacts
        ( service
        , Artifacts
          { { queued_location
            , artifact::Persistence {artifact::persistence::Persistent{}}
            }
          }
        , std::chrono::milliseconds {0}
        )
      };

    ASSERT_NE
      ( get_if<mcs::tiered_storage::service::result::TimedOut>
          ( queued.at (queued_location)
          )
      , nullptr
      )
      << queued_location.path() << ": "
      << fmt::format ("{}", queued.at (queued_location))
      ;

    aborts.reserve (2UL);
    std::generate_n
      ( std::back_inserter (aborts)
      , 2UL
      , [&]
        {
          return std::async
            ( std::launch::async
            , [&]() noexcept
              {
                service.abort();
              }
            );
        }
      );

    std::ranges::for_each
      ( aborts
      , [] (auto& operation)
        {
          EXPECT_EQ
            ( operation.wait_for (std::chrono::milliseconds {100})
            , std::future_status::timeout
            );
        }
      );

    gate.release();

    std::ranges::for_each
      ( aborts
      , [] (auto& operation)
        {
          operation.get();
        }
      );

    aborts.clear();

    std::ignore = context.run();

    auto const results {waiting.get()};
    auto const unavailable
      { get_if<mcs::tiered_storage::service::result::Unavailable>
          ( results.at (location)
          )
      };

    ASSERT_NE (unavailable, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_EQ (unavailable->type(), "service_aborted");
    EXPECT_FALSE (std::filesystem::exists (queued_location.path()));

    service.abort();
  }

  TEST_F (TieredStorageService, state_rejections_preserve_batch_context)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const location {artifact::Path {mountpoint() / "temporary"}};
    auto const second {artifact::Path {mountpoint() / "second"}};

    auto const temporary_persistence
      { artifact::Persistence {artifact::persistence::Temporary{}}
      };
    auto const persistent_persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };

    write (location.path(), "temporary data");
    write (second.path(), "second artifact");

    auto const initial
      { service.produced ({{location, temporary_persistence}})
      };
    ASSERT_NE (get_if<result::Status> (initial.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", initial.at (location))
      ;

    auto const mixed
      { service.produced
        ( { {location, persistent_persistence}
          , {second, temporary_persistence}
          }
        )
      };
    ASSERT_NE (get_if<result::Status> (mixed.at (second)), nullptr)
      << second.path() << ": "
      << fmt::format ("{}", mixed.at (second))
      ;

    auto const conflict {get_if<result::Conflict> (mixed.at (location))};
    ASSERT_NE (conflict, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", mixed.at (location))
      ;

    auto const cause {get_if<error::conflict::Artifact> (*conflict)};
    ASSERT_NE (cause, nullptr) << conflict->reason();
    EXPECT_EQ (cause->path(), location);
    EXPECT_TRUE
      ( same_persistence
        ( cause->existing().persistence()
        , temporary_persistence
        )
      );
    EXPECT_TRUE
      ( same_persistence
        ( cause->requested().persistence()
        , persistent_persistence
        )
      );

    auto const waited
      { wait_for_artifacts
        ( service
        , {{location, persistent_persistence}}
        , std::chrono::milliseconds {0}
        )
      };

    auto const unavailable
      { get_if<result::Unavailable> (waited.at (location))
      };
    ASSERT_NE (unavailable, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", waited.at (location));

    auto const mismatch
      { get_if<error::unavailable::Persistence> (*unavailable)
      };
    ASSERT_NE (mismatch, nullptr) << unavailable->reason();
    EXPECT_TRUE
      ( same_persistence (mismatch->existing(), temporary_persistence)
      );
    EXPECT_TRUE
      ( same_persistence (mismatch->requested(), persistent_persistence)
      );

    auto const current {service.status ({location})};
    auto const status {get_if<result::Status> (current.at (location))};
    ASSERT_NE (status, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", current.at (location))
      ;
    EXPECT_TRUE (is_state<artifact::state::LocalTemporary> (status->state()))
      << fmt::format ("actual state: {}", status->state())
      ;
    EXPECT_EQ (read_file (location.path()), "temporary data");

    service.finalize();
  }

  TEST_F (TieredStorageService, finalize_drains_admitted_production_batches)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::Artifacts;
    using mcs::tiered_storage::service::Paths;
    using mcs::tiered_storage::service::result::Status;
    using mcs::tiered_storage::service::result::Unavailable;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .export_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {1UL}
                , .capacity = Capacity {1UL}
                }
            }
          }
        }
      };

    auto artifacts {std::unordered_map<Path, Persistence>{}};
    auto paths {std::unordered_set<Path>{}};
    auto const content {std::string (64UL * 1024UL, 'x')};

    std::ranges::for_each
      ( std::views::iota (0UL, 128UL)
      , [&] (auto const index)
        {
          auto const path {mountpoint() / std::to_string (index)};
          write (path, content);
          artifacts.emplace (Path {path}, Persistence {Persistent{}});
          paths.emplace (Path {path});
        }
      );

    auto const request {Artifacts {std::move (artifacts)}};
    auto const queried {Paths {paths}};
    auto production
      { std::async
        ( std::launch::async
        , [&]
          {
            return service.produced (request);
          }
        )
      };
    auto const deadline
      { std::chrono::steady_clock::now() + std::chrono::seconds {5}
      };
    auto admitted {false};

    while (!admitted && std::chrono::steady_clock::now() < deadline)
    {
      auto const statuses {service.status (queried)};

      admitted = std::ranges::any_of
        ( paths
        , [&] (auto const& location)
          {
            return get_if<Status> (statuses.at (location)) != nullptr;
          }
        );

      std::this_thread::yield();
    }
    ASSERT_TRUE (admitted);

    service.finalize();

    std::ranges::for_each
      ( paths
      , [&] (auto const& location)
        {
          EXPECT_EQ
            ( read_file (backing() / location.path().filename())
            , content
            );
        }
      );

    auto const produced {production.get()};
    std::ranges::for_each
      ( paths
      , [&] (auto const& location)
        {
          EXPECT_NE (get_if<Status> (produced.at (location)), nullptr)
            << location.path() << ": "
            << fmt::format ("{}", produced.at (location));
        }
      );

    auto const rejected {service.produced (request)};

    for (auto const& location : paths)
    {
      auto const unavailable {get_if<Unavailable> (rejected.at (location))};
      ASSERT_NE (unavailable, nullptr)
        << location.path() << ": "
        << fmt::format ("{}", rejected.at (location))
        ;
      EXPECT_EQ (unavailable->type(), "service_not_accepting_artifacts");
    }

    service.finalize();
  }

  TEST_F (TieredStorageService, lexical_validation_preserves_batch_results)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const outside {artifact::Path {temporary_path() / "outside"}};
    auto const root {artifact::Path {mountpoint()}};
    auto name {std::string {"bad"}};
    name.push_back ('\0');
    name += "suffix";
    auto const null_byte {artifact::Path {mountpoint() / name}};
    auto const valid {artifact::Path {mountpoint() / "valid"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Temporary{}}
      };
    write (valid.path(), "valid");

    auto const request
      { mcs::tiered_storage::service::Artifacts
        { {outside, persistence}
        , {root, persistence}
        , {null_byte, persistence}
        , {valid, persistence}
        }
      };

    auto const produced {service.produced (request)};
    auto const waited
      { wait_for_artifacts (service, request, std::chrono::milliseconds {0})
      };

    auto const statuses {service.status ({outside, root, null_byte, valid})};
    auto const evicted {service.evict ({outside, root, null_byte, valid})};

    auto const batches {std::array {&produced, &waited, &statuses, &evicted}};

    for (auto const* results : batches)
    {
      for (auto const& path : std::array {outside, root, null_byte})
      {
        auto const invalid {get_if<result::Invalid> (results->at (path))};
        ASSERT_NE (invalid, nullptr)
          << path.path() << ": "
          << fmt::format ("{}", results->at (path))
          ;
        auto const argument {get_if<error::invalid::Argument> (*invalid)};
        ASSERT_NE (argument, nullptr) << invalid->reason();
        EXPECT_EQ (argument->path(), path);
        EXPECT_EQ
          ( argument->reason()
          , path == null_byte
            ? "artifact path contains a null byte"
            : "artifact location must be inside the mountpoint"
          );
      }

      EXPECT_NE (get_if<result::Status> (results->at (valid)), nullptr)
        << valid.path() << ": "
        << fmt::format ("{}", results->at (valid));
    }

    service.finalize();
  }

  TEST_F (TieredStorageService, wait_rechecks_symlinks_after_suspension)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    using mcs::tiered_storage::configuration::backing::PollInterval;
    using mcs::tiered_storage::service::result::Invalid;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .backing_poll_interval = PollInterval
                {std::chrono::milliseconds {10}}
            }
          }
        }
      };

    auto const path {artifact::Path {mountpoint() / "directory/file"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };

    auto context {asio::io_context{}};
    auto future
      { asio::co_spawn
        ( context
        , service.wait
          ( {{path, persistence}}
          , CorrelationID {"default"}
          , std::chrono::seconds {2}
          )
        , asio::use_future
        )
      };

    std::ignore = context.poll();

    ASSERT_EQ
      ( future.wait_for (std::chrono::milliseconds {0})
      , std::future_status::timeout
      );
    std::filesystem::create_directory_symlink
      ( temporary_path(), backing() / "directory"
      );
    std::ignore = context.run_for (std::chrono::seconds {1});

    ASSERT_EQ
      ( future.wait_for (std::chrono::milliseconds {0})
      , std::future_status::ready
      );

    auto const results {future.get()};
    EXPECT_NE (get_if<Invalid> (results.at (path)), nullptr)
      << path.path() << ": "
      << fmt::format ("{}", results.at (path))
      ;

    service.finalize();
  }

  TEST_F (TieredStorageService, wait_keeps_invalid_and_pending_results)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const outside {artifact::Path {temporary_path() / "outside"}};
    auto const missing {artifact::Path {mountpoint() / "missing"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };

    auto const results
      { wait_for_artifacts
        ( service
        , {{outside, persistence}, {missing, persistence}}
        , std::chrono::milliseconds {20}
        )
      };

    EXPECT_NE (get_if<result::Invalid> (results.at (outside)), nullptr)
      << outside.path() << ": "
      << fmt::format ("{}", results.at (outside))
      ;
    EXPECT_NE (get_if<result::TimedOut> (results.at (missing)), nullptr)
      << missing.path() << ": "
      << fmt::format ("{}", results.at (missing))
      ;

    service.finalize();
  }

  TEST_F (TieredStorageService, rejects_parent_components_before_normalizing)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    std::filesystem::create_directories (mountpoint() / "other/nested");
    std::filesystem::create_directory_symlink
      ( mountpoint() / "other/nested"
      , mountpoint() / "link"
      );
    write (mountpoint() / "result", "lexical target");
    write (mountpoint() / "other/result", "resolved target");

    auto const path {artifact::Path {mountpoint() / "link/../result"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    auto const produced {service.produced ({{path, persistence}})};
    auto const waited
      { wait_for_artifacts
        ( service
        , {{path, persistence}}
        , std::chrono::seconds {1}
        )
      };
    auto const status {service.status ({path})};
    auto const evicted {service.evict ({path})};

    for (auto const* results : std::array
         {&produced, &waited, &status, &evicted}
        )
    {
      auto const invalid {get_if<result::Invalid> (results->at (path))};
      ASSERT_NE (invalid, nullptr)
        << fmt::format ("{}", results->at (path));
      auto const argument {get_if<error::invalid::Argument> (*invalid)};
      ASSERT_NE (argument, nullptr) << invalid->reason();
      EXPECT_EQ (argument->path(), path);
      EXPECT_EQ
        ( argument->reason()
        , "artifact path must not contain '..' components"
        );
    }

    EXPECT_EQ (read_file (mountpoint() / "result"), "lexical target");
    EXPECT_EQ (read_file (mountpoint() / "other/result"), "resolved target");
    EXPECT_TRUE (std::filesystem::is_empty (backing()));
    service.finalize();
  }

  TEST_F (TieredStorageService, normalized_paths_preserve_original_results)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const path {artifact::Path {mountpoint() / "./file"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };

    write (mountpoint() / "file", "content");

    auto const produced {service.produced ({{path, persistence}})};
    ASSERT_NE (get_if<result::Status> (produced.at (path)), nullptr)
      << path.path() << ": "
      << fmt::format ("{}", produced.at (path))
      ;

    auto const evicted {service.evict ({path})};
    ASSERT_NE (get_if<result::Status> (evicted.at (path)), nullptr)
      << path.path() << ": "
      << fmt::format ("{}", evicted.at (path))
      ;

    auto const waited
      { wait_for_artifacts
        ( service
        , {{path, persistence}}
        , std::chrono::seconds {2}
        )
      };
    auto const status {get_if<result::Status> (waited.at (path))};
    ASSERT_NE (status, nullptr)
      << path.path() << ": "
      << fmt::format ("{}", waited.at (path))
      ;
    EXPECT_EQ (status->path(), path);
    EXPECT_EQ (read_file (mountpoint() / "file"), "content");

    service.finalize();
  }

  TEST_F (TieredStorageService, equivalent_paths_share_temporary_state)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const original {artifact::Path {mountpoint() / "file"}};
    auto const alias {artifact::Path {mountpoint() / "./file"}};
    auto const temporary
      { artifact::Persistence {artifact::persistence::Temporary{}}
      };
    auto const persistent
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (original.path(), "content");

    auto const produced {service.produced ({{original, temporary}})};
    ASSERT_TRUE (produced.success());

    auto const queried {service.status ({alias})};
    auto const status {get_if<result::Status> (queried.at (alias))};
    ASSERT_NE (status, nullptr) << fmt::format ("{}", queried.at (alias));
    EXPECT_EQ (status->path(), alias);
    EXPECT_TRUE (is_state<artifact::state::LocalTemporary> (status->state()));

    auto const conflicting {service.produced ({{alias, persistent}})};
    auto const conflict {get_if<result::Conflict> (conflicting.at (alias))};
    ASSERT_NE (conflict, nullptr)
      << fmt::format ("{}", conflicting.at (alias))
      ;

    auto const cause {get_if<error::conflict::Artifact> (*conflict)};
    ASSERT_NE (cause, nullptr);
    EXPECT_EQ (cause->path(), alias);
    EXPECT_EQ (cause->existing().path(), alias);
    EXPECT_EQ (cause->requested().path(), alias);

    auto const mismatched
      { wait_for_artifacts
        ( service, {{alias, persistent}}, std::chrono::milliseconds {0}
        )
      };
    auto const rejected {get_if<result::Unavailable> (mismatched.at (alias))};
    ASSERT_NE (rejected, nullptr)
      << fmt::format ("{}", mismatched.at (alias));

    auto const mismatch {get_if<error::unavailable::Persistence> (*rejected)};
    ASSERT_NE (mismatch, nullptr);
    EXPECT_EQ (mismatch->path(), alias);
    EXPECT_TRUE (same_persistence (mismatch->existing(), temporary));
    EXPECT_TRUE (same_persistence (mismatch->requested(), persistent));

    auto const evicted {service.evict ({alias})};
    auto const removed {get_if<result::Status> (evicted.at (alias))};
    ASSERT_NE (removed, nullptr) << fmt::format ("{}", evicted.at (alias));
    EXPECT_EQ (removed->path(), alias);
    EXPECT_TRUE (is_state<artifact::state::Released> (removed->state()));
    EXPECT_FALSE (std::filesystem::exists (original.path()));

    auto const waited
      { wait_for_artifacts
        ( service, {{original, temporary}}, std::chrono::milliseconds {0}
        )
      };
    auto const unavailable
      { get_if<result::Unavailable> (waited.at (original))
      };
    ASSERT_NE (unavailable, nullptr)
      << fmt::format ("{}", waited.at (original))
      ;

    auto const absent {get_if<error::unavailable::Artifact> (*unavailable)};
    ASSERT_NE (absent, nullptr);
    EXPECT_EQ (absent->path(), original);

    auto const& existing {absent->existing()};
    ASSERT_TRUE (existing.has_value());
    if (existing.has_value())
    {
      EXPECT_EQ (existing->path(), original);
    }

    service.finalize();
  }

  TEST_F (TieredStorageService, equivalent_paths_share_persistent_state)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto gate {ReadGate{}};
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    auto const original {artifact::Path {mountpoint() / "file"}};
    auto const alias {artifact::Path {mountpoint() / "./file"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (original.path(), "content");
    ASSERT_TRUE (service.produced ({{original, persistence}}).success());
    ASSERT_TRUE (gate.wait_until_entered());

    auto eviction
      { std::async
        ( std::launch::async
        , [&]
          {
            return service.evict ({alias});
          }
        )
      };
    EXPECT_EQ
      ( eviction.wait_for (std::chrono::milliseconds {50})
      , std::future_status::timeout
      );

    gate.release();

    auto const evicted {eviction.get()};
    auto const removed {get_if<result::Status> (evicted.at (alias))};
    ASSERT_NE (removed, nullptr) << fmt::format ("{}", evicted.at (alias));
    EXPECT_EQ (removed->path(), alias);
    EXPECT_TRUE (is_state<artifact::state::BackingOnly> (removed->state()));
    EXPECT_FALSE (std::filesystem::exists (original.path()));

    auto const waited
      { wait_for_artifacts
        ( service, {{original, persistence}}, std::chrono::seconds {5}
        )
      };
    auto const imported {get_if<result::Status> (waited.at (original))};
    ASSERT_NE (imported, nullptr) << fmt::format ("{}", waited.at (original));
    EXPECT_EQ (imported->path(), original);
    EXPECT_TRUE
      ( is_state<artifact::state::LocalAndBacking> (imported->state())
      );
    EXPECT_EQ (read_file (original.path()), "content");

    service.finalize();
  }

  TEST_F (TieredStorageService, equivalent_paths_share_pending_import)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto gate {ReadGate{}};
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    auto const original {artifact::Path {mountpoint() / "remote"}};
    auto const alias {artifact::Path {mountpoint() / "./remote"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (backing() / "remote", "content");

    auto context {asio::io_context{}};
    auto first
      { asio::co_spawn
        ( context
        , service.wait
          ( {{original, persistence}}
          , CorrelationID {"default"}
          , std::chrono::seconds {5}
          )
        , asio::use_future
        )
      };
    auto second
      { asio::co_spawn
        ( context
        , service.wait
          ( {{alias, persistence}}
          , CorrelationID {"default"}
          , std::chrono::seconds {5}
          )
        , asio::use_future
        )
      };

    std::ignore = context.poll();

    ASSERT_TRUE (gate.wait_until_entered());

    gate.release();

    std::ignore = context.run();

    auto const first_result {first.get()};
    auto const second_result {second.get()};
    auto const first_status
      { get_if<result::Status> (first_result.at (original))
      };
    auto const second_status
      { get_if<result::Status> (second_result.at (alias))
      };
    ASSERT_NE (first_status, nullptr)
      << fmt::format ("{}", first_result.at (original))
      ;
    ASSERT_NE (second_status, nullptr)
      << fmt::format ("{}", second_result.at (alias))
      ;
    EXPECT_EQ (first_status->path(), original);
    EXPECT_EQ (second_status->path(), alias);
    EXPECT_EQ (read_file (original.path()), "content");

    service.finalize();
  }

  TEST_F (TieredStorageService, equivalent_paths_rebind_export_failure)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const original {artifact::Path {mountpoint() / "blocked/data"}};
    auto const alias {artifact::Path {mountpoint() / "blocked/./data"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (original.path(), "content");
    write (backing() / "blocked", "not a directory");
    ASSERT_TRUE (service.produced ({{original, persistence}}).success());

    auto const evicted {service.evict ({alias})};
    auto const failure {get_if<result::Failed> (evicted.at (alias))};
    ASSERT_NE (failure, nullptr) << fmt::format ("{}", evicted.at (alias));

    auto const cause {get_if<error::failed::io::Write> (*failure)};
    ASSERT_NE (cause, nullptr) << failure->reason();
    EXPECT_EQ (cause->path(), alias);
    EXPECT_EQ (cause->location(), backing() / "blocked/data");
    EXPECT_NE
      ( failure->reason().find (alias.path().string())
      , std::string::npos
      ) << failure->reason()
      ;

    auto const code {get_if<error::diagnostic::Code> (cause->diagnostic())};
    ASSERT_NE (code, nullptr) << cause->diagnostic().message();
    EXPECT_EQ
      ( code->native().value()
      , std::make_error_code (std::errc::not_a_directory).value()
      );
    EXPECT_FALSE (code->native().category().empty());
    EXPECT_EQ (read_file (original.path()), "content");

    mcs::testing::require_exception
      ( [&]
        {
          service.finalize();
        }
      , mcs::testing::Assert<error::failed::Unbacked>
        { [&] (auto const& unbacked)
          {
            ASSERT_EQ (unbacked.paths().size(), 1UL);
            EXPECT_EQ (unbacked.paths().front(), original);
          }
        }
      );
  }

  TEST_F (TieredStorageService, equivalent_paths_rebind_import_failure)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto gate {ReadGate{}};
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    auto const original {artifact::Path {mountpoint() / "remote"}};
    auto const alias {artifact::Path {mountpoint() / "./remote"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (backing() / "remote", "backing data");

    auto const timed_out
      { wait_for_artifacts
        ( service, {{original, persistence}}, std::chrono::milliseconds {0}
        )
      };
    ASSERT_NE (get_if<result::TimedOut> (timed_out.at (original)), nullptr);
    ASSERT_TRUE (gate.wait_until_entered());
    write (original.path(), "other data");

    gate.release();

    auto const waited
      { wait_for_artifacts
        ( service, {{alias, persistence}}, std::chrono::seconds {5}
        )
      };
    auto const conflict {get_if<result::Conflict> (waited.at (alias))};
    ASSERT_NE (conflict, nullptr) << fmt::format ("{}", waited.at (alias));

    auto const cause {get_if<error::conflict::Exists> (*conflict)};
    ASSERT_NE (cause, nullptr);
    EXPECT_EQ (cause->path(), alias);
    EXPECT_EQ (cause->location(), original.path());
    EXPECT_EQ (read_file (original.path()), "other data");

    service.abort();
  }

  TEST_F (TieredStorageService, export_does_not_replace_late_destination)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto const named_staging {require_named_staging()};
    auto gate {ReadGate{}};
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };
    auto const path {artifact::Path {mountpoint() / "file"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "local data");

    auto const produced {service.produced ({{path, persistence}})};
    ASSERT_NE (get_if<result::Status> (produced.at (path)), nullptr)
      << path.path() << ": "
      << fmt::format ("{}", produced.at (path))
      ;

    ASSERT_TRUE (gate.wait_until_entered());

    auto const staging {std::filesystem::directory_iterator {backing()}};

    ASSERT_NE (staging, std::filesystem::directory_iterator{});
    EXPECT_EQ (std::filesystem::file_size (staging->path()), 10UL);
    EXPECT_EQ
      ( std::filesystem::status (staging->path()).permissions()
        & std::filesystem::perms::mask
      , std::filesystem::perms::none
      );

    std::filesystem::permissions
      ( staging->path()
      , std::filesystem::perms::owner_read
      );
    EXPECT_EQ (read_file (staging->path()), std::string (10UL, '\0'));

    std::filesystem::permissions
      ( staging->path()
      , std::filesystem::perms::none
      );
    write (backing() / "file", "other data");

    gate.release();

    auto const evicted {service.evict ({path})};
    auto const conflict {get_if<result::Conflict> (evicted.at (path))};
    ASSERT_NE (conflict, nullptr)
      << path.path() << ": "
      << fmt::format ("{}", evicted.at (path))
      ;

    auto const exists {get_if<error::conflict::Exists> (*conflict)};
    ASSERT_NE (exists, nullptr) << conflict->reason();
    EXPECT_EQ (exists->path(), path);
    EXPECT_EQ (exists->location(), backing() / "file");
    EXPECT_EQ (read_file (backing() / "file"), "other data");
    EXPECT_EQ (read_file (path.path()), "local data");
    EXPECT_EQ
      ( std::ranges::distance
          ( std::filesystem::directory_iterator {backing()}
          )
      , 1
      );
    ASSERT_TRUE (service.forget ({path}).success());
    EXPECT_FALSE (std::filesystem::exists (path.path()));
    EXPECT_EQ (read_file (backing() / "file"), "other data");

    service.finalize();
  }

  TEST_F (TieredStorageService, import_does_not_replace_late_destination)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto const publication {NamedPublication{}};
    auto gate {ReadGate{}};
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    auto const path {artifact::Path {mountpoint() / "file"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (backing() / "file", "backing data");

    auto context {asio::io_context{}};
    auto future
      { asio::co_spawn
        ( context
        , service.wait
          ( {{path, persistence}}
          , CorrelationID {"default"}
          , std::chrono::seconds {2}
          )
        , asio::use_future
        )
      };

    std::ignore = context.poll();

    ASSERT_TRUE (gate.wait_until_entered());

    auto const staging {std::filesystem::directory_iterator {mountpoint()}};
    ASSERT_NE (staging, std::filesystem::directory_iterator{});
    EXPECT_EQ (std::filesystem::file_size (staging->path()), 12UL);
    EXPECT_EQ
      ( std::filesystem::status (staging->path()).permissions()
        & std::filesystem::perms::mask
      , std::filesystem::perms::none
      );

    std::filesystem::permissions
      ( staging->path()
      , std::filesystem::perms::owner_read
      );
    EXPECT_EQ (read_file (staging->path()), std::string (12UL, '\0'));

    std::filesystem::permissions
      ( staging->path()
      , std::filesystem::perms::none
      );
    write (path.path(), "other data");

    gate.release();

    std::ignore = context.run_for (std::chrono::seconds {2});

    ASSERT_EQ
      ( future.wait_for (std::chrono::milliseconds {0})
      , std::future_status::ready
      );

    auto const waited {future.get()};
    auto const conflict {get_if<result::Conflict> (waited.at (path))};
    ASSERT_NE (conflict, nullptr)
      << path.path() << ": "
      << fmt::format ("{}", waited.at (path))
      ;

    auto const exists {get_if<error::conflict::Exists> (*conflict)};
    ASSERT_NE (exists, nullptr) << conflict->reason();
    EXPECT_EQ (exists->path(), path);
    EXPECT_EQ (exists->location(), path.path());
    EXPECT_EQ (read_file (path.path()), "other data");
    EXPECT_EQ (read_file (backing() / "file"), "backing data");
    EXPECT_EQ
      ( std::ranges::distance
          ( std::filesystem::directory_iterator {mountpoint()}
          )
      , 1
      );

    service.abort();
  }

  TEST_F (TieredStorageService, export_keeps_open_source_after_replacement)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto gate {ReadGate{}};
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    auto const path {artifact::Path {mountpoint() / "file"}};
    auto const outside {temporary_path() / "outside"};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "original data");
    write (outside, "outside data");

    auto const produced {service.produced ({{path, persistence}})};
    ASSERT_NE (get_if<result::Status> (produced.at (path)), nullptr)
      << path.path() << ": "
      << fmt::format ("{}", produced.at (path))
      ;
    ASSERT_TRUE (gate.wait_until_entered());

    std::filesystem::rename (path.path(), mountpoint() / "moved");
    std::filesystem::create_symlink (outside, path.path());

    gate.release();

    service.finalize();

    EXPECT_EQ (read_file (backing() / "file"), "original data");
    EXPECT_EQ (read_file (outside), "outside data");
    EXPECT_TRUE (std::filesystem::is_symlink (path.path()));
  }

  TEST_F (TieredStorageService, rejects_symlinks_below_artifact_roots)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::result::Invalid;

    struct Link
    {
      bool local{};
      bool parent{};
    };
    auto const links
      { std::array
        { Link {.local = true, .parent = true}
        , Link {.local = true, .parent = false}
        , Link {.local = false, .parent = true}
        , Link {.local = false, .parent = false}
        }
      };

    auto index {0UL};
    auto const target_kinds
      { std::array<std::string, 3> {"inside", "outside", "missing"}
      };

    for (auto const& link : links)
    {
      for (auto const& target_kind : target_kinds)
      {
        auto const base {temporary_path() / std::to_string (index++)};
        auto const local_root {base / "local"};
        auto const backing_root {base / "backing"};
        auto const root {link.local ? local_root : backing_root};
        auto const target
          { target_kind == "inside"
            ? root / "target"
            : base / target_kind
          };
        auto const link_path
          { root / (link.parent ? "directory" : "directory/artifact")
          };
        SCOPED_TRACE (root.string() + "/" + target_kind);
        std::filesystem::create_directories (local_root);
        std::filesystem::create_directories (backing_root);

        if (target_kind != "missing")
        {
          write (target / "artifact", "untouched");
        }

        if (link.parent)
        {
          std::filesystem::create_directory_symlink (target, link_path);
        }
        else
        {
          std::filesystem::create_directories (root / "directory");
          std::filesystem::create_symlink (target / "artifact", link_path);
        }

        auto service
          { Service
            { Configuration
              { Mountpoint {local_root}
              , Backing {backing_root}
              }
            }
          };

        auto const location {Path {local_root / "directory/artifact"}};
        auto const request
          { mcs::tiered_storage::service::Artifacts
            { {location, Persistence {Persistent{}}}
            }
          };

        auto const produced {service.produced (request)};
        auto const waited
          { wait_for_artifacts
              ( service, request, std::chrono::milliseconds {0}
              )
          };
        auto const evicted {service.evict ({location})};
        auto const statuses {service.status ({location})};
        auto const batches
          { std::array {&produced, &waited, &evicted, &statuses}
          };

        for (auto const* results : batches)
        {
          auto const invalid {get_if<Invalid> (results->at (location))};
          ASSERT_NE (invalid, nullptr)
            << location.path() << ": "
            << fmt::format ("{}", results->at (location))
            ;
          EXPECT_EQ
            ( invalid->reason()
            , "artifact path contains a symlink: artifact='"
              + location.path().string() + "', location='"
              + link_path.string() + "'"
            );

          auto const cause
            { get_if
              < mcs::tiered_storage::service::error::invalid::Validation
              > (*invalid)
            };

          ASSERT_NE (cause, nullptr) << invalid->reason();
          EXPECT_EQ (cause->path(), location);
          EXPECT_EQ (cause->location(), link_path);
          EXPECT_TRUE
            ( cause->violation().visit
              ( [] (auto const& value) noexcept
                {
                  return std::is_same_v
                    < mcs::tiered_storage::service::error
                        ::invalid::validation::Symlink
                    , std::decay_t<decltype (value)>
                    >;
                }
              )
            );
        }

        service.finalize();

        if (target_kind != "missing")
        {
          EXPECT_EQ (read_file (target / "artifact"), "untouched");
        }
        else
        {
          EXPECT_FALSE (std::filesystem::exists (target));
        }
      }
    }
  }

  TEST_F (TieredStorageService, eviction_rejects_replaced_parent_directory)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::result::Invalid;

    auto const outside {temporary_path() / "outside"};
    std::filesystem::create_directories (outside);
    write (outside / "artifact", "untouched");

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "directory/artifact"}};
    write (location.path(), "published");

    auto const produced
      { service.produced ({{location, Persistence {Persistent{}}}})
      };
    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::Status>
          ( produced.at (location)
          )
      , nullptr
      )
      << location.path() << ": "
      << fmt::format ("{}", produced.at (location))
      ;

    std::filesystem::rename
      ( mountpoint() / "directory", mountpoint() / "original"
      );
    std::filesystem::create_directory_symlink
      ( outside, mountpoint() / "directory"
      );

    auto const evicted {service.evict ({location})};
    EXPECT_NE (get_if<Invalid> (evicted.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", evicted.at (location))
      ;

    auto const forgotten {service.forget ({location})};
    EXPECT_NE (get_if<Invalid> (forgotten.at (location)), nullptr);
    EXPECT_EQ (read_file (outside / "artifact"), "untouched");
    EXPECT_EQ (read_file (mountpoint() / "original/artifact"), "published");
  }

  TEST_F (TieredStorageService, transfers_support_maximum_length_basenames)
  {
    namespace artifact = mcs::tiered_storage::artifact;

    auto const name_max {::pathconf (mountpoint().c_str(), _PC_NAME_MAX)};
    ASSERT_GT (name_max, 0L);
    auto const name {std::string (static_cast<std::size_t> (name_max), 'x')};
    auto const location {artifact::Path {mountpoint() / name}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (location.path(), "content");

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const produced {service.produced ({{location, persistence}})};
    ASSERT_TRUE (produced.success())
      << fmt::format ("{}", produced.at (location));
    auto const evicted {service.evict ({location})};
    ASSERT_TRUE (evicted.success())
      << fmt::format ("{}", evicted.at (location));
    EXPECT_FALSE (std::filesystem::exists (location.path()));
    EXPECT_EQ (read_file (backing() / name), "content");

    auto const restored
      { wait_for_artifacts
        ( service
        , {{location, persistence}}
        , std::chrono::seconds {5}
        )
      };
    ASSERT_TRUE (restored.success())
      << fmt::format ("{}", restored.at (location));
    EXPECT_EQ (read_file (location.path()), "content");

    service.finalize();
  }

  TEST_F (TieredStorageService, transfers_without_rename_noreplace)
  {
    namespace artifact = mcs::tiered_storage::artifact;

    auto const publication {NamedPublication{}};

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const path {artifact::Path {mountpoint() / "file"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    auto const backing_file {backing() / "file"};
    write (path.path(), "content");
    auto const alias {temporary_path() / "alias"};
    std::filesystem::create_hard_link (path.path(), alias);

    auto const produced {service.produced ({{path, persistence}})};
    ASSERT_TRUE (produced.success()) << fmt::format ("{}", produced.at (path));

    auto const evicted {service.evict ({path})};
    ASSERT_TRUE (evicted.success()) << fmt::format ("{}", evicted.at (path));
    EXPECT_EQ (payload_bytes.exchange (0), 7UL);
    EXPECT_TRUE (std::filesystem::is_empty (mountpoint()));
    EXPECT_EQ (read_file (alias), "content");
    EXPECT_EQ (read_file (backing_file), "content");
    EXPECT_EQ (std::filesystem::hard_link_count (backing_file), 1UL);
    auto const backing_alias {backing() / "alias"};
    std::filesystem::create_hard_link (backing_file, backing_alias);
    payload_bytes.store (0);

    auto const restored
      { wait_for_artifacts
        ( service
        , {{path, persistence}}
        , std::chrono::seconds {5}
        )
      };
    ASSERT_TRUE (restored.success()) << fmt::format ("{}", restored.at (path));
    EXPECT_EQ (payload_bytes.load(), 7UL);

    EXPECT_EQ (read_file (path.path()), "content");
    EXPECT_EQ (std::filesystem::hard_link_count (path.path()), 1UL);
    EXPECT_EQ (rename_noreplace_attempts.load(), 1UL);

    ASSERT_TRUE (service.forget ({path}).success());
    EXPECT_FALSE (std::filesystem::exists (backing_file));
    EXPECT_EQ (read_file (backing_alias), "content");
    service.finalize();
  }

  TEST_F (TieredStorageService, unsupported_publication_does_not_copy)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    auto const publication {NamedPublication{}};
    named_link_error.store (std::errc::operation_not_supported);

    auto service
      { Service
        { Configuration { Mountpoint {mountpoint()}
                        , Backing {backing()}
                        }
        }
      };

    auto const path {artifact::Path {mountpoint() / "file"}};

    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "content");

    ASSERT_TRUE (service.produced ({{path, persistence}}).success());

    auto const evicted {service.evict ({path})};
    ASSERT_FALSE (evicted.success());
    EXPECT_NE
      ( fmt::format ("{}", evicted.at (path))
          .find ("no supported no-replace publication method")
      , std::string::npos
      );

    EXPECT_EQ (payload_bytes.load(), 0UL);
    EXPECT_TRUE (std::filesystem::exists (path.path()));
    EXPECT_TRUE (std::filesystem::is_empty (backing()));

    service.abort();
  }

  TEST_F (TieredStorageService, anonymous_publication_copies_once)
  {
    namespace artifact = mcs::tiered_storage::artifact;

    auto const publication {NamedPublication{}};

    anonymous_open_error.store (std::errc{});

    try
    {
      auto const probe
        { mcs::util::syscall::open
          ( backing().c_str()
          , O_TMPFILE | O_WRONLY | O_CLOEXEC
          , 0000
          )
        };

      mcs::util::syscall::close (probe);
    }
    catch (mcs::util::syscall::Error const& error)
    {
      try
      {
        std::rethrow_if_nested (error);
      }
      catch (std::system_error const& cause)
      {
        auto const code {cause.code()};

        if (  code == std::errc::operation_not_supported
           || code == std::errc::invalid_argument
           || code == std::errc::is_a_directory
           || code == std::errc::function_not_supported
           )
        {
          GTEST_SKIP() << "anonymous staging is unsupported";
        }
      }

      throw;
    }

    // A named-link attempt must fail; success proves anonymous publication.
    named_link_error.store (std::errc::permission_denied);

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const path {artifact::Path {mountpoint() / "file"}};

    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "content");

    ASSERT_TRUE (service.produced ({{path, persistence}}).success());

    auto const evicted {service.evict ({path})};
    ASSERT_TRUE (evicted.success()) << fmt::format ("{}", evicted.at (path));

    EXPECT_EQ (payload_bytes.load(), 7UL);
    EXPECT_EQ (read_file (backing() / "file"), "content");
    EXPECT_EQ (std::filesystem::hard_link_count (backing() / "file"), 1UL);

    service.finalize();
  }

  TEST_F (TieredStorageService, publication_permission_error_is_not_cached)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    auto const publication {NamedPublication{}};
    anonymous_open_error.store (std::errc::permission_denied);

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const path {artifact::Path {mountpoint() / "file"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "content");

    ASSERT_TRUE (service.produced ({{path, persistence}}).success());

    auto const rejected {service.evict ({path})};
    ASSERT_FALSE (rejected.success());
    EXPECT_NE
      ( fmt::format ("{}", rejected.at (path)).find ("Permission denied")
      , std::string::npos
      );
    EXPECT_EQ (payload_bytes.load(), 0UL);
    EXPECT_TRUE (std::filesystem::is_empty (backing()));

    anonymous_open_error.store (std::errc::operation_not_supported);
    ASSERT_TRUE (service.produced ({{path, persistence}}, true).success());

    auto const evicted {service.evict ({path})};
    ASSERT_TRUE (evicted.success()) << fmt::format ("{}", evicted.at (path));

    EXPECT_EQ (payload_bytes.load(), 7UL);
    EXPECT_EQ (rename_noreplace_attempts.load(), 2UL);

    service.finalize();
  }

  TEST_F (TieredStorageService, probes_each_destination_mount_only_on_use)
  {
    namespace artifact = mcs::tiered_storage::artifact;

    auto const shared_memory {std::filesystem::path {"/dev/shm"}};

    auto const local
      { mcs::util::syscall::fstatat (AT_FDCWD, mountpoint().c_str(), 0)
      };

    try
    {
      auto const shared
         { mcs::util::syscall::fstatat (AT_FDCWD, shared_memory.c_str(), 0)
         };

      if (shared.st_dev == local.st_dev)
      {
        GTEST_SKIP() << "a separate writable tmpfs is required";
      }

      mcs::util::syscall::access (shared_memory.c_str(), W_OK);
    }
    catch (mcs::util::syscall::Error const& error)
    {
      try
      {
        std::rethrow_if_nested (error);
      }
      catch (std::system_error const& cause)
      {
        auto const code {cause.code()};

        if (  code == std::errc::no_such_file_or_directory
           || code == std::errc::permission_denied
           || code == std::errc::read_only_file_system
           )
        {
          GTEST_SKIP() << "a separate writable tmpfs is required";
        }
      }

      throw;
    }

    auto const other_mount
      { mcs::util::TemporaryDirectory
        { mcs::util::NonExistingPath
          { shared_memory / temporary_path().parent_path().filename()}
        }
      };

    auto const publication {NamedPublication{}};

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {other_mount.path()}
          }
        }
      };

    EXPECT_EQ (rename_noreplace_attempts.load(), 0UL);

    auto const path {artifact::Path {mountpoint() / "file"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "content");

    ASSERT_TRUE (service.produced ({{path, persistence}}).success());

    auto const evicted {service.evict ({path})};
    ASSERT_TRUE (evicted.success()) << fmt::format ("{}", evicted.at (path));

    EXPECT_EQ (rename_noreplace_attempts.load(), 1UL);
    EXPECT_EQ (payload_bytes.exchange (0), 7UL);

    auto const restored
      { wait_for_artifacts
        ( service
        , {{path, persistence}}
        , std::chrono::seconds {5}
        )
      };
    ASSERT_TRUE (restored.success()) << fmt::format ("{}", restored.at (path));

    EXPECT_EQ (rename_noreplace_attempts.load(), 2UL);
    EXPECT_EQ (payload_bytes.load(), 7UL);

    service.finalize();
  }

  TEST_F (TieredStorageService, publication_cleanup_failure_keeps_both_copies)
  {
    namespace artifact = mcs::tiered_storage::artifact;

    auto const publication {NamedPublication{}};

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const path {artifact::Path {mountpoint() / "file"}};

    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };

    write (path.path(), "content");

    fail_staging_removal.store (true);

    ASSERT_TRUE (service.produced ({{path, persistence}}).success());

    auto const evicted {service.evict ({path})};
    ASSERT_FALSE (evicted.success());
    EXPECT_NE
      ( fmt::format ("{}", evicted.at (path)).find ("staging cleanup failed")
      , std::string::npos
      );

    EXPECT_EQ (read_file (path.path()), "content");
    EXPECT_EQ (read_file (backing() / "file"), "content");

    EXPECT_EQ (std::filesystem::hard_link_count (backing() / "file"), 2UL);

    service.abort();
  }

  TEST_F (TieredStorageService, transfers_do_not_follow_staging_symlinks)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::Artifacts;
    using mcs::tiered_storage::service::error::failed::Unbacked;
    using mcs::tiered_storage::service::result::Failed;

    auto const named_staging {require_named_staging()};

    auto const outside {temporary_path() / "outside"};
    write (outside, "untouched");

    auto const path {std::filesystem::path {"artifact"}};
    auto const suffix
      { fmt::format
        ( "{:x}-{:x}"
        , mcs::util::syscall::getpid()
        , std::hash<std::filesystem::path>{} (path)
        )
      };
    auto const export_staging {backing() / (".mcs-staging-" + suffix)};
    auto const import_staging {mountpoint() / (".mcs-import-" + suffix)};
    std::filesystem::create_symlink (outside, export_staging);

    auto const location {Path {mountpoint() / "artifact"}};
    write (location.path(), "published");

    {
      auto service
        { Service
          { Configuration
            { Mountpoint {mountpoint()}
            , Backing {backing()}
            }
          }
        };

      auto const produced
        { service.produced ({{location, Persistence {Persistent{}}}})
        };
      EXPECT_NE
        ( get_if<mcs::tiered_storage::service::result::Status>
            ( produced.at (location)
            )
        , nullptr
        )
        << location.path() << ": "
        << fmt::format ("{}", produced.at (location))
        ;

      mcs::testing::require_exception
        ( [&]
          {
            service.finalize();
          }
        , mcs::testing::assert_type_and_what<Unbacked>
            ( fmt::format
              ( "persistent artifacts are not backed: {}"
              , location.path().string()
              )
            )
        );
    }

    EXPECT_EQ (read_file (outside), "untouched");
    EXPECT_TRUE (std::filesystem::is_symlink (export_staging));
    ASSERT_TRUE (std::filesystem::remove (location.path()));
    write (backing() / "artifact", "remote");
    std::filesystem::create_symlink (outside, import_staging);

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const waited
      { wait_for_artifacts
        ( service
        , Artifacts {{location, Persistence {Persistent{}}}}
        , std::chrono::seconds {5}
        )
      };
    EXPECT_NE (get_if<Failed> (waited.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", waited.at (location))
      ;
    EXPECT_FALSE (std::filesystem::exists (location.path()));
    EXPECT_EQ (read_file (outside), "untouched");
    EXPECT_TRUE (std::filesystem::is_symlink (import_staging));
    ASSERT_TRUE (std::filesystem::remove (import_staging));

    for (auto const iteration : std::views::iota (0UL, 4UL))
    {
      SCOPED_TRACE (iteration);

      auto const restored
        { wait_for_artifacts
          ( service
          , {{location, Persistence {Persistent{}}}}
          , std::chrono::seconds {5}
          )
        };

      ASSERT_NE
        ( get_if<mcs::tiered_storage::service::result::Status>
            ( restored.at (location)
            )
        , nullptr
        )
        << location.path() << ": "
        << fmt::format ("{}", restored.at (location))
        ;
      EXPECT_EQ (read_file (location.path()), "remote");

      auto const evicted {service.evict ({location})};
      ASSERT_NE
        ( get_if<mcs::tiered_storage::service::result::Status>
            ( evicted.at (location)
            )
        , nullptr
        )
        << location.path() << ": "
        << fmt::format ("{}", evicted.at (location))
        ;
      EXPECT_FALSE (std::filesystem::exists (location.path()));
    }

    service.finalize();
  }

  TEST_F (TieredStorageService, exports_resist_concurrent_parent_symlinks)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::result::Failed;
    using mcs::tiered_storage::service::result::Invalid;
    using mcs::tiered_storage::service::result::Status;

    auto const directory {backing() / "directory"};
    auto const alternate {backing() / "alternate"};
    auto const parked {backing() / "parked"};
    auto const outside {temporary_path() / "outside"};
    std::filesystem::create_directories (directory);
    std::filesystem::create_directories (outside);
    std::filesystem::create_directory_symlink (outside, alternate);

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .export_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {2UL}
                , .capacity = Capacity {4UL}
                }
            }
          }
        }
      };

    auto const content {std::string (16UL * 1024UL, 'x')};

    std::ranges::for_each
      ( std::views::iota (0UL, 64UL)
      , [&] (auto const index)
        {
          write
            ( mountpoint() / "directory" / std::to_string (index), content
            );
        }
      );

    auto ready {std::barrier {2}};
    auto swaps {std::atomic_size_t {0UL}};
    auto failure {std::exception_ptr{}};
    auto replacement
      { std::jthread
        { [&] (std::stop_token stop) noexcept
          {
            auto recreated {0UL};

            while (!stop.stop_requested())
            {
              try
              {
                std::filesystem::rename (directory, parked);
                for (;;)
                {
                  auto error {std::error_code{}};
                  std::filesystem::rename (alternate, directory, error);
                  if (!error)
                  {
                    break;
                  }
                  if (  error != std::errc::is_a_directory
                     && error != std::errc::directory_not_empty
                     && error != std::errc::file_exists
                     )
                  {
                    throw std::filesystem::filesystem_error
                      { "replace export parent"
                      , alternate
                      , directory
                      , error
                      };
                  }

                  // A worker can recreate the parent between renames.
                  std::filesystem::rename
                    ( directory
                    , backing() / fmt::format ("recreated-{}", recreated++)
                    );
                }

                std::filesystem::rename (parked, alternate);
              }
              catch (...)
              {
                failure = std::current_exception();

                if (swaps.load() == 0UL)
                {
                  ready.arrive_and_wait();
                }

                return;
              }

              if (swaps.fetch_add (1UL) == 0UL)
              {
                ready.arrive_and_wait();
              }
            }
          }
        }
      };

    ready.arrive_and_wait();

    std::ranges::for_each
      ( std::views::iota (0UL, 64UL)
      , [&] (auto const index)
        {
          auto const location
            { Path {mountpoint() / "directory" / std::to_string (index)}
            };
          auto const produced
            { service.produced ({{location, Persistence {Persistent{}}}})
            };
          auto const& outcome {produced.at (location)};

          EXPECT_TRUE
            (  get_if<Status> (outcome)
            || get_if<Invalid> (outcome)
            || get_if<Failed> (outcome)
            );
        }
      );

    service.abort();

    replacement.request_stop();
    replacement.join();

    if (failure)
    {
      std::rethrow_exception (failure);
    }

    EXPECT_GT (swaps.load(), 0UL);
    EXPECT_TRUE (std::filesystem::is_empty (outside));

    std::ranges::for_each
      ( std::views::iota (0UL, 64UL)
      , [&] (auto const index)
        {
          EXPECT_EQ
            ( read_file (mountpoint() / "directory" / std::to_string (index))
            , content
            );
        }
      );
  }

  TEST_F (TieredStorageService, aborted_operations_remain_unavailable)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::result::Unavailable;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const location {Path {mountpoint() / "artifact"}};
    auto const persistence {Persistence {Persistent{}}};
    write (mountpoint() / "artifact", "data");

    std::ignore = service.produced ({{location, persistence}});
    service.finalize();
    service.abort();

    auto const rejected {service.produced ({{location, persistence}})};
    auto const production_unavailable
      { get_if<Unavailable> (rejected.at (location))
      };
    ASSERT_NE (production_unavailable, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", rejected.at (location))
      ;
    EXPECT_EQ (production_unavailable->type(), "service_aborted");

    auto const evicted {service.evict ({location})};
    auto const unavailable {get_if<Unavailable> (evicted.at (location))};
    ASSERT_NE (unavailable, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", evicted.at (location))
      ;
    EXPECT_EQ (unavailable->reason(), "service was aborted");
    EXPECT_EQ (unavailable->type(), "service_aborted");

    auto const remote {Path {mountpoint() / "remote"}};
    write (backing() / "remote", "remote data");
    auto const waited
      { wait_for_artifacts
          ( service
          , {{remote, persistence}}
          , std::chrono::milliseconds {0}
          )
      };
    auto const wait_unavailable {get_if<Unavailable> (waited.at (remote))};
    ASSERT_NE (wait_unavailable, nullptr)
      << remote.path() << ": "
      << fmt::format ("{}", waited.at (remote))
      ;
    EXPECT_EQ (wait_unavailable->reason(), "service was aborted");
    EXPECT_EQ (wait_unavailable->type(), "service_aborted");
  }

  TEST_F (TieredStorageService, writes_persistent_artifact_for_export)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .export_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {2UL}
                , .capacity = Capacity {4UL}
                }
            }
          }
        }
      };
    write (mountpoint() / "a/output", "persistent data");

    auto const location {Path {mountpoint() / "a/output"}};
    std::ignore = service.produced
      ( {{location, Persistence {Persistent{}}}}
      );
    service.finalize();

    EXPECT_EQ (read_file (backing() / "a/output"), "persistent data");
    auto const results {service.status ({location})};
    auto const status
      { get_if<mcs::tiered_storage::service::result::Status>
          ( results.at (location)
          )
      };
    ASSERT_NE (status, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
        ( status->state()
        )
      ) << fmt::format ("actual state: {}", status->state())
      ;
  }

  TEST_F (TieredStorageService, lists_only_recorded_artifact_states)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    using mcs::tiered_storage::service::result::Status;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    write (mountpoint() / "unknown_local", "unregistered");
    write (backing() / "unknown_backing", "unregistered");

    auto const empty {service.list()};
    EXPECT_TRUE (empty.success());
    EXPECT_EQ (empty.size(), 0UL);

    auto const shared {artifact::Path {mountpoint() / "./shared"}};
    auto const alias {artifact::Path {mountpoint() / "shared"}};
    auto const local {artifact::Path {mountpoint() / "local"}};
    auto const persistent
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    auto const temporary
      { artifact::Persistence {artifact::persistence::Temporary{}}
      };
    write (shared.path(), "shared data");
    write (local.path(), "local data");

    auto const produced
      { service.produced ({{shared, persistent}, {local, temporary}})
      };

    ASSERT_TRUE (produced.success());

    service.finalize();

    ASSERT_TRUE (service.evict ({alias}).success());

    auto const evicted {service.list()};
    ASSERT_TRUE (evicted.success());
    ASSERT_EQ (evicted.size(), 2UL);

    auto const remote {get_if<Status> (evicted.at (shared))};
    auto const transient {get_if<Status> (evicted.at (local))};
    ASSERT_NE (remote, nullptr);
    ASSERT_NE (transient, nullptr);
    EXPECT_EQ (remote->path(), shared);
    EXPECT_TRUE (is_state<artifact::state::BackingOnly> (remote->state()));
    EXPECT_TRUE (same_persistence (remote->persistence(), persistent));
    EXPECT_TRUE
      ( is_state<artifact::state::LocalTemporary> (transient->state())
      );

    ASSERT_TRUE (service.forget ({alias}).success());

    service.abort();

    auto const after_abort {service.list()};
    ASSERT_TRUE (after_abort.success());
    ASSERT_EQ (after_abort.size(), 2UL);

    auto const released {get_if<Status> (after_abort.at (shared))};
    ASSERT_NE (released, nullptr);
    EXPECT_EQ (released->path(), shared);
    EXPECT_TRUE (is_state<artifact::state::Released> (released->state()));
    EXPECT_TRUE (same_persistence (released->persistence(), persistent));
  }

  TEST_F (TieredStorageService, forget_only_removes_registered_copies)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const temporary {artifact::Path {mountpoint() / "temporary"}};
    auto const shared {artifact::Path {mountpoint() / "shared"}};
    auto const alias {artifact::Path {mountpoint() / "./shared"}};
    auto const unknown {artifact::Path {mountpoint() / "unknown"}};
    auto const persistent
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    auto const transient
      { artifact::Persistence {artifact::persistence::Temporary{}}
      };

    write (temporary.path(), "temporary data");
    write (shared.path(), "shared data");
    write (unknown.path(), "unregistered");
    write (backing() / "unknown", "other data");

    auto const produced
      { service.produced ({{temporary, transient}, {shared, persistent}})
      };
    ASSERT_TRUE (produced.success());
    ASSERT_TRUE (service.evict ({shared}).success());

    write (backing() / "temporary", "unrelated");
    write (shared.path(), "unmanaged local file");

    auto const results {service.forget ({temporary, alias, unknown})};
    EXPECT_FALSE (results.success());
    EXPECT_EQ (results.size(), 3UL);
    EXPECT_NE (get_if<result::Unknown> (results.at (unknown)), nullptr);

    auto const local {get_if<result::Status> (results.at (temporary))};
    auto const remote {get_if<result::Status> (results.at (alias))};
    ASSERT_NE (local, nullptr);
    ASSERT_NE (remote, nullptr);
    EXPECT_TRUE (is_state<artifact::state::Released> (local->state()));
    EXPECT_TRUE (is_state<artifact::state::Released> (remote->state()));
    EXPECT_TRUE (same_persistence (local->persistence(), transient));
    EXPECT_TRUE (same_persistence (remote->persistence(), persistent));
    EXPECT_EQ (remote->path(), alias);
    EXPECT_FALSE (std::filesystem::exists (temporary.path()));
    EXPECT_FALSE (std::filesystem::exists (backing() / "shared"));
    EXPECT_EQ (read_file (backing() / "temporary"), "unrelated");
    EXPECT_EQ (read_file (unknown.path()), "unregistered");
    EXPECT_EQ (read_file (backing() / "unknown"), "other data");
    EXPECT_EQ (read_file (shared.path()), "unmanaged local file");

    ASSERT_TRUE (service.forget ({shared, temporary}).success());
    EXPECT_FALSE (service.produced ({{shared, persistent}}).success());
    EXPECT_FALSE (service.produced ({{shared, persistent}}, true).success());

    write (backing() / "shared", "unrelated");
    auto const waited
      { wait_for_artifacts
        ( service, {{shared, persistent}}, std::chrono::milliseconds {0}
        )
      };
    EXPECT_NE (get_if<result::Unavailable> (waited.at (shared)), nullptr);

    service.finalize();

    EXPECT_TRUE (service.forget ({shared}).success());
    EXPECT_EQ (read_file (backing() / "shared"), "unrelated");
    EXPECT_EQ (read_file (shared.path()), "unmanaged local file");

    service.abort();

    auto const rejected {service.forget ({shared})};
    auto const failure {get_if<result::Unavailable> (rejected.at (shared))};
    ASSERT_NE (failure, nullptr);
    EXPECT_EQ (failure->type(), "service_aborted");
  }

  TEST_F (TieredStorageService, forget_retries_only_remaining_backing_copy)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const path {artifact::Path {mountpoint() / "data"}};
    auto const remote {backing() / "data"};
    auto const persistent
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "shared data");

    ASSERT_TRUE (service.produced ({{path, persistent}}).success());

    service.finalize();

    auto const cleanup {mcs::nonstd::make_scope_exit
      ([]() noexcept
        {
          removals_until_failure.store (0);
        })};
    // Fail backing removal, not the earlier local removal.
    removals_until_failure.store (2);

    auto const failed {service.forget ({path})};
    EXPECT_NE (get_if<result::Failed> (failed.at (path)), nullptr);
    EXPECT_FALSE (std::filesystem::exists (path.path()));
    EXPECT_EQ (read_file (remote), "shared data");

    auto const statuses {service.status ({path})};
    auto const status {get_if<result::Status> (statuses.at (path))};
    ASSERT_NE (status, nullptr);
    EXPECT_TRUE (is_state<artifact::state::BackingOnly> (status->state()));

    write (path.path(), "unmanaged");

    ASSERT_TRUE (service.forget ({path}).success());
    EXPECT_FALSE (std::filesystem::exists (remote));
    EXPECT_EQ (read_file (path.path()), "unmanaged");
  }

  TEST_F (TieredStorageService, forget_accepts_missing_managed_files)
  {
    namespace artifact = mcs::tiered_storage::artifact;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const path {artifact::Path {mountpoint() / "data"}};
    auto const persistent
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "data");

    ASSERT_TRUE (service.produced ({{path, persistent}}).success());

    service.finalize();

    ASSERT_TRUE (std::filesystem::remove (path.path()));
    ASSERT_TRUE (std::filesystem::remove (backing() / "data"));
    EXPECT_FALSE (service.evict ({path}).success());
    EXPECT_TRUE (service.forget ({path}).success());
  }

  TEST_F (TieredStorageService, forget_serializes_with_exports_and_repeats)
  {
    namespace artifact = mcs::tiered_storage::artifact;

    auto gate {ReadGate{}};
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .export_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {1UL}
                , .capacity = Capacity {2UL}
                }
            }
          }
        }
      };

    auto const running {artifact::Path {mountpoint() / "running"}};
    auto const queued {artifact::Path {mountpoint() / "queued"}};
    auto const persistent
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };

    auto requests {std::vector<std::future<bool>>{}};
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    write (running.path(), "first");
    write (queued.path(), "second");

    ASSERT_TRUE (service.produced ({{running, persistent}}).success());
    ASSERT_TRUE (gate.wait_until_entered());
    ASSERT_TRUE (service.produced ({{queued, persistent}}).success());

    std::generate_n
      ( std::back_inserter (requests)
      , 2UL
      , [&]
        {
          return std::async
            ( std::launch::async
            , [&]
              {
                return service.forget ({running}).success();
              }
            );
        }
      );
    EXPECT_EQ
      ( requests.front().wait_for (std::chrono::milliseconds {50})
      , std::future_status::timeout
      );
    ASSERT_TRUE (service.forget ({queued}).success());
    EXPECT_FALSE (std::filesystem::exists (queued.path()));

    gate.release();

    EXPECT_TRUE (requests.front().get());
    EXPECT_TRUE (requests.back().get());

    service.finalize();

    EXPECT_TRUE (std::filesystem::is_empty (mountpoint()));
    EXPECT_TRUE (std::filesystem::is_empty (backing()));
  }

  TEST_F (TieredStorageService, forget_wakes_wait_and_suppresses_import)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto gate_storage {std::optional<ReadGate>{}};
    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .import_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {1UL}
                , .capacity = Capacity {2UL}
                }
            }
          }
        }
      };
    auto const running {artifact::Path {mountpoint() / "running"}};
    auto const queued {artifact::Path {mountpoint() / "queued"}};
    auto const persistent
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };

    write (backing() / "running", "first");
    write (queued.path(), "second");

    ASSERT_TRUE (service.produced ({{queued, persistent}}).success());
    ASSERT_TRUE (service.evict ({queued}).success());

    auto& gate {gate_storage.emplace()};

    auto context {asio::io_context{}};
    auto removal {std::future<bool>{}};
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    auto first
      { asio::co_spawn
        ( context
        , service.wait
          ( {{running, persistent}}
          , CorrelationID {"default"}
          , std::chrono::seconds {5}
          )
        , asio::use_future
        )
      };

    std::ignore = context.poll();

    ASSERT_TRUE (gate.wait_until_entered());

    auto second
      { asio::co_spawn
        ( context
        , service.wait
          ( {{queued, persistent}}
          , CorrelationID {"default"}
          , std::chrono::seconds {5}
          )
        , asio::use_future
        )
      };

    std::ignore = context.poll();

    ASSERT_TRUE (service.forget ({queued}).success());

    std::ignore = context.run_for (std::chrono::milliseconds {100});

    ASSERT_EQ
      ( second.wait_for (std::chrono::milliseconds {0})
      , std::future_status::ready
      );

    auto const waited {second.get()};

    EXPECT_NE (get_if<result::Unavailable> (waited.at (queued)), nullptr);

    removal = std::async
      ( std::launch::async
      , [&]
        {
          return service.forget ({running}).success();
        }
      );

    EXPECT_EQ
      ( removal.wait_for (std::chrono::milliseconds {50})
      , std::future_status::timeout
      );

    gate.release();

    EXPECT_TRUE (removal.get());

    std::ignore = context.run();

    auto const interrupted {first.get()};

    EXPECT_NE
      ( get_if<result::Unavailable> (interrupted.at (running)), nullptr
      );

    service.finalize();

    EXPECT_TRUE (std::filesystem::is_empty (mountpoint()));
    EXPECT_TRUE (std::filesystem::is_empty (backing()));
  }

  TEST_F (TieredStorageService, temporary_artifact_is_removed_not_backed)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Temporary;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    write (mountpoint() / "temporary", "temporary data");
    write (mountpoint() / "second-temporary", "more temporary data");

    auto const location {Path {mountpoint() / "temporary"}};
    auto const second {Path {mountpoint() / "second-temporary"}};

    std::ignore = service.produced
      ( { {location, Persistence {Temporary{}}}
        , {second, Persistence {Temporary{}}}
        }
      );

    std::ignore = service.evict ({location, second});

    service.finalize();

    EXPECT_FALSE (std::filesystem::exists (mountpoint() / "temporary"));
    EXPECT_FALSE
      ( std::filesystem::exists (mountpoint() / "second-temporary")
      );
    EXPECT_FALSE (std::filesystem::exists (backing() / "temporary"));
    EXPECT_FALSE (std::filesystem::exists (backing() / "second-temporary"));
  }

  TEST_F (TieredStorageService, persistent_eviction_waits_and_allows_reimport)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const content {std::string (16UL * 1024UL * 1024UL, 'x')};
    write (mountpoint() / "persistent", content);

    auto const location {Path {mountpoint() / "persistent"}};
    std::ignore = service.produced ({{location, Persistence {Persistent{}}}});

    for (auto const iteration : std::views::iota (0, 3))
    {
      SCOPED_TRACE (iteration);
      auto const evicted {service.evict ({location})};
      auto const status
        { get_if<mcs::tiered_storage::service::result::Status>
            ( evicted.at (location)
            )
        };

      ASSERT_NE (status, nullptr)
        << location.path() << ": "
        << fmt::format ("{}", evicted.at (location))
        ;
      EXPECT_TRUE
        ( is_state<mcs::tiered_storage::artifact::state::BackingOnly>
          ( status->state()
          )
        ) << fmt::format ("actual state: {}", status->state())
        ;
      EXPECT_FALSE (std::filesystem::exists (mountpoint() / "persistent"));
      EXPECT_EQ (read_file (backing() / "persistent"), content);

      auto const repeated {service.evict ({location})};
      EXPECT_NE
        ( get_if<mcs::tiered_storage::service::result::Status>
            ( repeated.at (location)
            )
        , nullptr
        )
        << location.path() << ": "
        << fmt::format ("{}", repeated.at (location))
        ;

      service.finalize();

      auto const restored
        { wait_for_artifacts
          ( service
          , {{location, Persistence {Persistent{}}}}
          , std::chrono::seconds {5}
          )
        };

      auto const local
        { get_if<mcs::tiered_storage::service::result::Status>
            ( restored.at (location)
            )
        };
      ASSERT_NE (local, nullptr)
        << location.path() << ": "
        << fmt::format ("{}", restored.at (location))
        ;
      EXPECT_TRUE
        ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
          ( local->state()
          )
        ) << fmt::format ("actual state: {}", local->state())
        ;
      EXPECT_EQ (read_file (mountpoint() / "persistent"), content);
    }
  }

  TEST_F (TieredStorageService, temporary_registration_rejects_released_paths)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {artifact::Path {mountpoint() / "temporary"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Temporary{}}
      };
    write (location.path(), "first generation");

    auto const first {service.produced ({{location, persistence}})};
    auto const repeated {service.produced ({{location, persistence}})};
    auto const initial_status {get_if<result::Status> (first.at (location))};
    auto const repeated_status
      { get_if<result::Status> (repeated.at (location))
      };

    ASSERT_NE (initial_status, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", first.at (location))
      ;
    ASSERT_NE (repeated_status, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", repeated.at (location))
      ;
    EXPECT_TRUE
      ( is_state<artifact::state::LocalTemporary> (initial_status->state())
      ) << fmt::format ("actual state: {}", initial_status->state())
      ;
    EXPECT_TRUE
      ( is_state<artifact::state::LocalTemporary> (repeated_status->state())
      ) << fmt::format ("actual state: {}", repeated_status->state())
      ;

    auto const evicted {service.evict ({location})};
    auto const released {get_if<result::Status> (evicted.at (location))};
    ASSERT_NE (released, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", evicted.at (location))
      ;
    EXPECT_TRUE (is_state<artifact::state::Released> (released->state()))
      << fmt::format ("actual state: {}", released->state())
      ;
    EXPECT_FALSE (std::filesystem::exists (location.path()));

    write (location.path(), "second generation");
    auto const rejected {service.produced ({{location, persistence}})};
    auto const conflict {get_if<result::Conflict> (rejected.at (location))};
    ASSERT_NE (conflict, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", rejected.at (location))
      ;

    auto const cause {get_if<error::conflict::Artifact> (*conflict)};
    ASSERT_NE (cause, nullptr) << conflict->reason();
    EXPECT_EQ (cause->path(), location);
    EXPECT_TRUE
      ( same_persistence (cause->existing().persistence(), persistence)
      );
    EXPECT_TRUE
      ( same_persistence (cause->requested().persistence(), persistence)
      );
    EXPECT_TRUE
      ( is_state<artifact::state::Released> (cause->existing().state())
      ) << fmt::format ("actual state: {}", cause->existing().state())
      ;
    EXPECT_TRUE
      ( is_state<artifact::state::LocalTemporary>
        ( cause->requested().state()
        )
      ) << fmt::format ("actual state: {}", cause->requested().state())
      ;

    auto const queried {service.status ({location})};
    auto const unchanged {get_if<result::Status> (queried.at (location))};
    ASSERT_NE (unchanged, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", queried.at (location))
      ;
    EXPECT_TRUE (is_state<artifact::state::Released> (unchanged->state()))
      << fmt::format ("actual state: {}", unchanged->state())
      ;
    EXPECT_EQ (read_file (location.path()), "second generation");

    service.finalize();
  }

  TEST_F (TieredStorageService, temporary_eviction_is_permanent)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Temporary;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    write (mountpoint() / "temporary", "temporary");

    auto const location {Path {mountpoint() / "temporary"}};
    auto const unknown {Path {mountpoint() / "unknown"}};
    auto const invalid {Path {temporary_path() / "outside"}};

    std::ignore = service.produced ({{location, Persistence {Temporary{}}}});

    auto const results {service.evict ({location, unknown, invalid})};
    EXPECT_EQ (results.size(), 3UL);
    auto const status
      { get_if<mcs::tiered_storage::service::result::Status>
          ( results.at (location)
          )
      };
    ASSERT_NE (status, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::Released>
        ( status->state()
        )
      ) << fmt::format ("actual state: {}", status->state())
      ;
    EXPECT_FALSE (std::filesystem::exists (mountpoint() / "temporary"));
    EXPECT_FALSE (std::filesystem::exists (backing() / "temporary"));
    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::Unknown>
          ( results.at (unknown)
          )
      , nullptr
      ) << unknown.path() << ": "
        << fmt::format ("{}", results.at (unknown))
      ;
    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::Invalid>
          ( results.at (invalid)
          )
      , nullptr
      ) << invalid.path() << ": "
        << fmt::format ("{}", results.at (invalid))
      ;

    auto const repeated {service.evict ({location})};
    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::Status>
          ( repeated.at (location)
          )
      , nullptr
      ) << location.path() << ": "
        << fmt::format ("{}", repeated.at (location))
      ;

    auto const waited
      { wait_for_artifacts
        ( service
        , {{location, Persistence {Temporary{}}}}
        , std::chrono::seconds {1}
        )
      };

    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::Unavailable>
          ( waited.at (location)
          )
      , nullptr
      ) << location.path() << ": "
        << fmt::format ("{}", waited.at (location))
      ;
  }

  TEST_F (TieredStorageService, failed_export_keeps_local_data_on_eviction)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::artifact::state::ExportFailed;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    write (mountpoint() / "blocked/data", "keep this data");
    write (backing() / "blocked", "not a directory");

    auto const location {Path {mountpoint() / "blocked/data"}};

    std::ignore = service.produced ({{location, Persistence {Persistent{}}}});

    auto const results {service.evict ({location})};
    auto const failure
      { get_if<mcs::tiered_storage::service::result::Failed>
          ( results.at (location)
          )
      };
    ASSERT_NE (failure, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;

    auto const write_failure
      { get_if<mcs::tiered_storage::service::error::failed::io::Write>
        ( *failure
        )
      };
    ASSERT_NE (write_failure, nullptr) << failure->reason();
    EXPECT_EQ (write_failure->path(), location);
    EXPECT_EQ (write_failure->location(), backing() / "blocked/data");

    auto const code
      { get_if<mcs::tiered_storage::service::error::diagnostic::Code>
        ( write_failure->diagnostic()
        )
      };
    ASSERT_NE (code, nullptr) << write_failure->diagnostic().message();
    EXPECT_EQ
      ( code->native().value()
      , std::make_error_code (std::errc::not_a_directory).value()
      );
    EXPECT_FALSE (code->native().category().empty());
    EXPECT_NE
      ( failure->reason().find ((backing() / "blocked").string())
      , std::string::npos
      ) << failure->reason()
      ;
    EXPECT_EQ (read_file (mountpoint() / "blocked/data"), "keep this data");

    auto const statuses {service.status ({location})};
    auto const status
      { get_if<mcs::tiered_storage::service::result::Status>
          ( statuses.at (location)
          )
      };
    ASSERT_NE (status, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", statuses.at (location))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::ExportFailed>
        ( status->state()
        )
      ) << fmt::format ("actual state: {}", status->state())
      ;

    auto const error
      { status->state().visit
        ( mcs::util::overloaded
        { [] (ExportFailed const& failed) noexcept
          {
            return &failed.error;
          }
        , [] (auto const&) noexcept -> std::string const*
          {
            return nullptr;
          }
        }
        )
      };

    ASSERT_NE (error, nullptr)
      << fmt::format ("actual state: {}", status->state())
      ;
    EXPECT_EQ (*error, "export failed");

    auto const repeated {service.evict ({location})};
    auto const repeated_failure
      { get_if<mcs::tiered_storage::service::result::Failed>
          ( repeated.at (location)
          )
      };
    ASSERT_NE (repeated_failure, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", repeated.at (location))
      ;
    EXPECT_NE
      ( repeated_failure->reason().find
          ( "exporting artifact '" + location.path().string() + "' failed"
          )
      , std::string::npos
      ) << repeated_failure->reason()
      ;
  }

  TEST_F (TieredStorageService, retry_recovers_exports_after_failed_finalize)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const path {artifact::Path {mountpoint() / "blocked/data"}};
    auto const alias {artifact::Path {mountpoint() / "blocked/./data"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "content");
    write (backing() / "blocked", "not a directory");

    ASSERT_TRUE (service.produced ({{path, persistence}}).success());

    mcs::testing::require_exception
      ( [&]
        {
          service.finalize();
        }
      , mcs::testing::Assert<error::failed::Unbacked>
        { [&] (auto const& failure)
          {
            ASSERT_EQ (failure.paths().size(), 1UL);
            EXPECT_EQ (failure.paths().front(), path);
          }
        }
      );

    EXPECT_FALSE (service.produced ({{path, persistence}}).success());

    ASSERT_TRUE (std::filesystem::remove (backing() / "blocked"));
    std::ignore = std::filesystem::create_directory (backing() / "blocked");
    write (backing() / "blocked/data", "other data");

    auto const conflicting {service.produced ({{alias, persistence}}, true)};
    EXPECT_NE (get_if<result::Conflict> (conflicting.at (alias)), nullptr);
    EXPECT_EQ (read_file (backing() / "blocked/data"), "other data");

    auto const previous {service.evict ({alias})};
    auto const previous_failure {get_if<result::Failed> (previous.at (alias))};
    ASSERT_NE (previous_failure, nullptr);
    auto const previous_cause
      { get_if<error::failed::io::Write> (*previous_failure)
      };
    ASSERT_NE (previous_cause, nullptr);

    auto const previous_code
      { get_if<error::diagnostic::Code> (previous_cause->diagnostic())
      };
    ASSERT_NE (previous_code, nullptr);
    EXPECT_EQ (previous_code->native().value(), ENOTDIR);
    ASSERT_TRUE (std::filesystem::remove (backing() / "blocked/data"));

    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( []() noexcept
          {
            fail_next_truncate.store (false);
          }
        )
      };

    fail_next_truncate.store (true);

    auto const retried {service.produced ({{alias, persistence}}, true)};
    auto const scheduled {get_if<result::Status> (retried.at (alias))};
    ASSERT_NE (scheduled, nullptr) << fmt::format ("{}", retried.at (alias));
    EXPECT_EQ (scheduled->path(), alias);
    EXPECT_TRUE (is_state<artifact::state::LocalDirty> (scheduled->state()));

    auto const evicted {service.evict ({alias})};
    auto const failed {get_if<result::Failed> (evicted.at (alias))};
    ASSERT_NE (failed, nullptr) << fmt::format ("{}", evicted.at (alias));

    auto const cause {get_if<error::failed::io::Write> (*failed)};
    ASSERT_NE (cause, nullptr);
    EXPECT_EQ (cause->path(), alias);

    auto const code {get_if<error::diagnostic::Code> (cause->diagnostic())};
    ASSERT_NE (code, nullptr);
    EXPECT_EQ (code->native().value(), EFBIG);
    EXPECT_EQ (read_file (path.path()), "content");

    ASSERT_TRUE (service.produced ({{alias, persistence}}, true).success());

    service.finalize();

    EXPECT_EQ (read_file (backing() / "blocked/data"), "content");
    EXPECT_TRUE (service.produced ({{path, persistence}}, true).success());
    ASSERT_TRUE (service.evict ({path}).success());

    auto const backed {service.produced ({{alias, persistence}}, true)};
    auto const status {get_if<result::Status> (backed.at (alias))};
    ASSERT_NE (status, nullptr) << fmt::format ("{}", backed.at (alias));
    EXPECT_TRUE (is_state<artifact::state::BackingOnly> (status->state()));

    EXPECT_FALSE (std::filesystem::exists (path.path()));
  }

  TEST_F (TieredStorageService, retry_rejects_new_and_temporary_artifacts)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const temporary {artifact::Path {mountpoint() / "temporary"}};
    auto const unknown {artifact::Path {mountpoint() / "new"}};
    auto const transient
      { artifact::Persistence {artifact::persistence::Temporary{}}
      };
    auto const persistent
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (temporary.path(), "temporary data");
    write (unknown.path(), "unregistered data");

    ASSERT_TRUE (service.produced ({{temporary, transient}}).success());

    service.finalize();

    auto const rejected
      { service.produced
        ( {{temporary, transient}, {unknown, persistent}}, true
        )
      };
    EXPECT_NE
      ( get_if<result::Unavailable> (rejected.at (temporary))
      , nullptr
      );
    EXPECT_NE (get_if<result::Unavailable> (rejected.at (unknown)), nullptr);

    auto const mismatched {service.produced ({{temporary, persistent}}, true)};
    EXPECT_NE
      ( get_if<result::Unavailable> (mismatched.at (temporary))
      , nullptr
      );
    EXPECT_TRUE (std::filesystem::is_empty (backing()));

    service.abort();

    auto const aborted {service.produced ({{unknown, persistent}}, true)};
    auto const unavailable
      { get_if<result::Unavailable> (aborted.at (unknown))
      };
    ASSERT_NE (unavailable, nullptr);
    EXPECT_EQ (unavailable->type(), "service_aborted");
  }

  TEST_F (TieredStorageService, concurrent_retries_are_drained_by_finalize)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const path {artifact::Path {mountpoint() / "blocked/data"}};
    auto const alias {artifact::Path {mountpoint() / "blocked/./data"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (path.path(), "content");
    write (backing() / "blocked", "not a directory");

    ASSERT_TRUE (service.produced ({{path, persistence}}).success());

    EXPECT_FALSE (service.evict ({path}).success());

    auto const unchanged {service.produced ({{path, persistence}})};
    auto const failed_status {get_if<result::Status> (unchanged.at (path))};
    ASSERT_NE (failed_status, nullptr);
    EXPECT_TRUE
      ( is_state<artifact::state::ExportFailed> (failed_status->state())
      );
    ASSERT_TRUE (std::filesystem::remove (backing() / "blocked"));

    auto gate {ReadGate{}};
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };
    ASSERT_TRUE (service.produced ({{path, persistence}}, true).success());
    ASSERT_TRUE (gate.wait_until_entered());

    auto retry
      { std::async
        ( std::launch::async
        , [&]
          {
            return service.produced ({{alias, persistence}}, true);
          }
        )
      };

    auto finalization
      { std::async
        ( std::launch::async
        , [&]
          {
            service.finalize();
          }
        )
      };

    EXPECT_EQ
      ( finalization.wait_for (std::chrono::milliseconds {50})
      , std::future_status::timeout
      );

    gate.release();

    auto const repeated {retry.get()};
    auto const status {get_if<result::Status> (repeated.at (alias))};
    ASSERT_NE (status, nullptr) << fmt::format ("{}", repeated.at (alias));
    EXPECT_EQ (status->path(), alias);
    EXPECT_TRUE
      ( is_state<artifact::state::LocalAndBacking> (status->state())
      );

    finalization.get();

    EXPECT_EQ (read_file (backing() / "blocked/data"), "content");
  }

  TEST_F (TieredStorageService, abort_releases_retries_waiting_for_capacity)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .export_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {1UL}
                , .capacity = Capacity {1UL}
                }
            }
          }
        }
      };

    auto const first {artifact::Path {mountpoint() / "blocked/first"}};
    auto const second {artifact::Path {mountpoint() / "blocked/second"}};
    auto const third {artifact::Path {mountpoint() / "blocked/third"}};
    auto const persistence
      { artifact::Persistence {artifact::persistence::Persistent{}}
      };
    write (first.path(), "first");
    write (second.path(), "second");
    write (third.path(), "third");
    write (backing() / "blocked", "not a directory");

    ASSERT_TRUE
      ( service.produced
        ( {{first, persistence}, {second, persistence}, {third, persistence}}
        ).success()
      );

    mcs::testing::require_exception
      ( [&]
        {
          service.finalize();
        }
      , mcs::testing::Assert<error::failed::Unbacked>
        { [] (auto const& failure)
          {
            EXPECT_EQ (failure.paths().size(), 3UL);
          }
        }
      );

    ASSERT_TRUE (std::filesystem::remove (backing() / "blocked"));

    auto gate {ReadGate{}};
    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    ASSERT_TRUE (service.produced ({{first, persistence}}, true).success());

    ASSERT_TRUE (gate.wait_until_entered());

    ASSERT_TRUE (service.produced ({{second, persistence}}, true).success());

    auto retry
      { std::async
        ( std::launch::async
        , [&]
          {
            return service.produced ({{third, persistence}}, true);
          }
        )
      };

    EXPECT_EQ
      ( retry.wait_for (std::chrono::milliseconds {50})
      , std::future_status::timeout
      );

    auto abort
      { std::async
        ( std::launch::async
        , [&]() noexcept
          {
            service.abort();
          }
        )
      };

    EXPECT_EQ
      ( retry.wait_for (std::chrono::seconds {2})
      , std::future_status::ready
      );

    gate.release();

    auto const rejected {retry.get()};
    auto const unavailable {get_if<result::Unavailable> (rejected.at (third))};
    ASSERT_NE (unavailable, nullptr)
      << fmt::format ("{}", rejected.at (third))
      ;
    EXPECT_EQ (unavailable->type(), "service_aborted");

    abort.get();

    EXPECT_EQ (read_file (third.path()), "third");
  }

  TEST_F (TieredStorageService, removal_failure_reports_artifact_context)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Temporary;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "temporary"}};
    write (location.path(), "temporary data");

    std::ignore = service.produced ({{location, Persistence {Temporary{}}}});

    ASSERT_TRUE (std::filesystem::remove (location.path()));

    std::filesystem::create_directories (location.path() / "child");

    auto const results {service.evict ({location})};
    auto const failure
      { get_if<mcs::tiered_storage::service::result::Failed>
          ( results.at (location)
          )
      };
    ASSERT_NE (failure, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_NE
      ( failure->reason().find
          ( "removing artifact '" + location.path().string() + "' failed"
          )
      , std::string::npos
      ) << failure->reason()
      ;

    auto const current {service.status ({location})};
    auto const unchanged
      { get_if<mcs::tiered_storage::service::result::Status>
        ( current.at (location)
        )
      };
    ASSERT_NE (unchanged, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", current.at (location))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::LocalTemporary>
        ( unchanged->state()
        )
      ) << fmt::format ("actual state: {}", unchanged->state())
      ;
  }

  TEST_F (TieredStorageService, finalize_lists_unbacked_artifacts)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    write (mountpoint() / "blocked/data", "persistent data");
    write (backing() / "blocked", "not a directory");

    auto const location {Path {mountpoint() / "blocked/data"}};

    std::ignore = service.produced ({{location, Persistence {Persistent{}}}});

    mcs::testing::require_exception
      ( [&]
        {
          service.finalize();
        }
      , mcs::testing::Assert
          < mcs::tiered_storage::service::error::failed::Unbacked
          >
          { [&] (auto const& error)
            {
              ASSERT_EQ (error.paths().size(), 1UL);
              EXPECT_EQ (error.paths().front(), location);
              EXPECT_NE
                ( std::string {error.what()}.find (location.path().string())
                , std::string::npos
                );
            }
          }
      );
  }

  TEST_F (TieredStorageService, missing_backing_copy_prevents_eviction)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    write (mountpoint() / "persistent", "keep this data");

    auto const location {Path {mountpoint() / "persistent"}};

    std::ignore = service.produced ({{location, Persistence {Persistent{}}}});

    service.finalize();

    ASSERT_TRUE (std::filesystem::remove (backing() / "persistent"));

    auto const results {service.evict ({location})};
    auto const failure
      { get_if<mcs::tiered_storage::service::result::Invalid>
          ( results.at (location)
          )
      };
    ASSERT_NE (failure, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_EQ
      ( failure->reason()
      , "artifact is not a regular file (missing): artifact='"
        + location.path().string() + "', "
        "location='" + (backing() / "persistent").string() + "'"
      );
    EXPECT_EQ (read_file (mountpoint() / "persistent"), "keep this data");

    auto const current {service.status ({location})};
    auto const unchanged
      { get_if<mcs::tiered_storage::service::result::Status>
        ( current.at (location)
        )
      };
    ASSERT_NE (unchanged, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", current.at (location))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
        ( unchanged->state()
        )
      ) << fmt::format ("actual state: {}", unchanged->state())
      ;
  }

  TEST_F (TieredStorageService, waits_for_remote_persistent_artifact)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;

    write (backing() / "remote", "remote data");
    write (backing() / "second-remote", "more remote data");

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "remote"}};
    auto const second {Path {mountpoint() / "second-remote"}};
    auto const results
      { wait_for_artifacts
        ( service
        , { {location, Persistence {Persistent{}}}
          , {second, Persistence {Persistent{}}}
          }
        , std::chrono::milliseconds {100}
        )
      };

    auto const status
      { get_if<mcs::tiered_storage::service::result::Status>
          ( results.at (location)
          )
      };

    EXPECT_EQ (results.size(), 2UL);
    EXPECT_EQ (read_file (mountpoint() / "remote"), "remote data");
    EXPECT_EQ
      ( read_file (mountpoint() / "second-remote"), "more remote data"
      );
    ASSERT_NE (status, nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
        ( status->state()
        )
      ) << fmt::format ("actual state: {}", status->state())
      ;
  }

  TEST_F (TieredStorageService, waits_for_delayed_remote_publication)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::Artifacts;
    using mcs::tiered_storage::service::result::Status;
    using std::chrono::milliseconds;

    auto const finite_timeout {std::chrono::seconds {30}};
    auto const timeouts
      { std::array<milliseconds, 2> {finite_timeout, milliseconds::max()}
      };

    for (auto const timeout : timeouts)
    {
      SCOPED_TRACE (timeout.count());

      auto const directory
        { mcs::testing::UniqTemporaryDirectory {"DelayedPublication"}
        };

      auto const local_mount {directory.path() / "mount"};
      auto const local_backing {directory.path() / "backing"};
      std::filesystem::create_directories (local_mount);
      std::filesystem::create_directories (local_backing);

      auto service
        { Service
          { Configuration
            { Mountpoint {local_mount}
            , Backing {local_backing}
            }
          }
        };

      auto const location {Path {local_mount / "remote"}};
      auto const artifacts
        { Artifacts {{{location, Persistence {Persistent{}}}}}
        };

      auto context {asio::io_context{}};
      auto future
        { asio::co_spawn
          ( context
          , service.wait (artifacts, CorrelationID {"default"}, timeout)
          , asio::use_future
          )
        };
      std::ignore = context.poll();

      ASSERT_EQ
        ( future.wait_for (milliseconds::zero())
        , std::future_status::timeout
        );
      ASSERT_FALSE (std::filesystem::exists (location.path()));

      // Publish only after the consumer has checked and suspended,
      // without notifying it through another local service operation.
      //
      write (local_backing / "staging", "remote data");
      std::filesystem::rename
        ( local_backing / "staging"
        , local_backing / "remote"
        );
      std::ignore = context.run_for (finite_timeout + std::chrono::seconds {5});

      ASSERT_EQ
        ( future.wait_for (milliseconds::zero())
        , std::future_status::ready
        );

      auto const results {future.get()};
      EXPECT_EQ (results.size(), 1UL);

      auto const status {get_if<Status> (results.at (location))};
      ASSERT_NE (status, nullptr)
        << location.path() << ": "
        << fmt::format ("{}", results.at (location))
        ;
      EXPECT_TRUE
        ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
          ( status->state()
          )
        ) << fmt::format ("actual state: {}", status->state())
        ;
      EXPECT_EQ (read_file (location.path()), "remote data");

      service.finalize();
    }
  }

  TEST_F (TieredStorageService, wait_keeps_imported_and_timed_out_results)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::result::Status;
    using mcs::tiered_storage::service::result::TimedOut;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };
    auto const location {Path {mountpoint() / "remote"}};
    auto const missing {Path {mountpoint() / "missing"}};
    auto const persistence {Persistence {Persistent{}}};

    write (backing() / "remote", "remote data");
    auto const imported
      { wait_for_artifacts
        (service, {{location, persistence}}, std::chrono::seconds {30})
      };
    ASSERT_NE (get_if<Status> (imported.at (location)), nullptr)
      << location.path() << ": " << fmt::format ("{}", imported.at (location))
      ;

    auto const results
      { wait_for_artifacts
        ( service
        , {{location, persistence}, {missing, persistence}}
        , std::chrono::milliseconds::zero()
        )
      };
    EXPECT_EQ (results.size(), 2UL);
    auto const status {get_if<Status> (results.at (location))};
    ASSERT_NE (status, nullptr)
      << location.path() << ": " << fmt::format ("{}", results.at (location))
      ;
    EXPECT_TRUE
      ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
        ( status->state()
        )
      ) << fmt::format ("actual state: {}", status->state())
      ;
    EXPECT_NE (get_if<TimedOut> (results.at (missing)), nullptr)
      << missing.path() << ": " << fmt::format ("{}", results.at (missing))
      ;

    service.finalize();
  }

  TEST_F (TieredStorageService, configured_poll_interval_and_notifications)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::configuration::backing::PollInterval;
    using mcs::tiered_storage::service::Artifacts;
    using mcs::tiered_storage::service::result::Status;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .backing_poll_interval = PollInterval
                {std::chrono::seconds {5}}
            }
          }
        }
      };

    auto const location {Path {mountpoint() / "remote"}};
    auto const artifacts
      { Artifacts {{{location, Persistence {Persistent{}}}}}
      };

    auto context {asio::io_context{}};
    auto future
      { asio::co_spawn
        ( context
        , service.wait
          (artifacts, CorrelationID {"default"}, std::chrono::seconds {10})
        , asio::use_future
        )
      };
    std::ignore = context.poll();

    write (backing() / "staging", "remote data");
    std::filesystem::rename (backing() / "staging", backing() / "remote");
    std::ignore = context.run_for (std::chrono::milliseconds {500});

    EXPECT_EQ
      ( future.wait_for (std::chrono::milliseconds::zero())
      , std::future_status::timeout
      );

    std::ignore = service.evict ({Path {mountpoint() / "unknown"}});
    std::ignore = context.run_for (std::chrono::seconds {2});

    ASSERT_EQ
      ( future.wait_for (std::chrono::milliseconds::zero())
      , std::future_status::ready
      );

    auto const results {future.get()};
    EXPECT_NE (get_if<Status> (results.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_EQ (read_file (location.path()), "remote data");

    service.finalize();
  }

  TEST_F (TieredStorageService, configured_poll_interval_respects_deadline)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::configuration::backing::PollInterval;
    using mcs::tiered_storage::service::result::TimedOut;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .backing_poll_interval = PollInterval
                {std::chrono::milliseconds::max()}
            }
          }
        }
      };
    auto const location {Path {mountpoint() / "missing"}};
    auto const start {std::chrono::steady_clock::now()};

    auto const results
      { wait_for_artifacts
        ( service
        , {{location, Persistence {Persistent{}}}}
        , std::chrono::milliseconds {20}
        )
      };

    auto const elapsed {std::chrono::steady_clock::now() - start};

    EXPECT_NE (get_if<TimedOut> (results.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
    EXPECT_GE (elapsed, std::chrono::milliseconds {20});
    EXPECT_LT (elapsed, std::chrono::seconds {1});
  }

  TEST_F (TieredStorageService, truncate_failure_removes_staging_files)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::error::diagnostic::Code;
    using mcs::tiered_storage::service::error::failed::io::Write;
    using mcs::tiered_storage::service::result::Failed;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            fail_next_truncate.store (false);
          }
        )
      };

    auto const check_failure
      { [&]
        ( auto const& results
        , Path const& location
        , std::filesystem::path const& root
        )
        {
          auto const failure {get_if<Failed> (results.at (location))};
          ASSERT_NE (failure, nullptr)
            << location.path() << ": "
            << fmt::format ("{}", results.at (location))
            ;

          auto const write_failure {get_if<Write> (*failure)};
          ASSERT_NE (write_failure, nullptr) << failure->reason();
          EXPECT_EQ (write_failure->path(), location);
          EXPECT_EQ (write_failure->location().parent_path(), root);

          auto const code {get_if<Code> (write_failure->diagnostic())};
          ASSERT_NE (code, nullptr) << write_failure->diagnostic().message();
          EXPECT_EQ (code->native().value(), EFBIG);
          EXPECT_NE (failure->reason().find ("ftruncate"), std::string::npos);
        }
      };

    auto const imported {Path {mountpoint() / "imported"}};
    write (backing() / "imported", "backing data");

    fail_next_truncate.store (true);

    auto const waited
      { wait_for_artifacts
        ( service
        , {{imported, Persistence {Persistent{}}}}
        , std::chrono::seconds {2}
        )
      };

    std::invoke (check_failure, waited, imported, mountpoint());

    EXPECT_TRUE (std::filesystem::is_empty (mountpoint()));
    EXPECT_EQ (read_file (backing() / "imported"), "backing data");

    auto const recovered
      { wait_for_artifacts
        ( service
        , {{imported, Persistence {Persistent{}}}}
        , std::chrono::seconds {2}
        )
      };

    ASSERT_TRUE (recovered.success())
      << fmt::format ("{}", recovered.at (imported))
      ;
    EXPECT_EQ (read_file (imported.path()), "backing data");

    auto const exported {Path {mountpoint() / "exported"}};
    write (exported.path(), "local data");

    fail_next_truncate.store (true);

    std::ignore = service.produced ({{exported, Persistence {Persistent{}}}});

    auto const evicted {service.evict ({exported})};
    std::invoke (check_failure, evicted, exported, backing());
    EXPECT_EQ (read_file (exported.path()), "local data");
    EXPECT_EQ
      ( std::ranges::distance
          ( std::filesystem::directory_iterator {backing()}
          )
      , 1
      );

    service.abort();
  }

  TEST_F (TieredStorageService, file_permissions_survive_export_and_import)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::Artifacts;
    using Permissions = std::filesystem::perms;

    struct Case
    {
      std::string name;
      Permissions permissions;
    };

    auto const cases
      { std::array<Case, 4>
        { Case
          { .name = "owner-only"
          , .permissions = Permissions::owner_all
          }
        , Case
          { .name = "executable"
          , .permissions = Permissions::owner_all
                         | Permissions::group_read | Permissions::group_exec
                         | Permissions::others_read | Permissions::others_exec
          }
        , Case
          { .name = "group-readable"
          , .permissions = Permissions::owner_read | Permissions::owner_write
                         | Permissions::group_read
          }
        , Case
          { .name = "read-only"
          , .permissions = Permissions::owner_read | Permissions::group_read
                         | Permissions::others_read
          }
        }
      };

    auto const previous_umask {::umask (0077)};
    auto const restore_umask
      { mcs::nonstd::make_scope_exit
        ( [previous_umask]() noexcept
          {
            std::ignore = ::umask (previous_umask);
          }
        )
      };

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    std::ranges::for_each
      ( cases
      , [&] (Case const& example)
        {
          SCOPED_TRACE (example.name);

          auto const location {Path {mountpoint() / example.name}};
          auto const remote {backing() / example.name};
          auto const artifacts
            { Artifacts {{location, Persistence {Persistent{}}}}
            };

          write (location.path(), "content");

          std::filesystem::permissions (location.path(), example.permissions);

          ASSERT_EQ
            ( std::filesystem::status (location.path()).permissions()
              & Permissions::mask
            , example.permissions
            );

          auto const produced {service.produced (artifacts)};
          ASSERT_TRUE (produced.success())
            << fmt::format ("{}", produced.at (location))
            ;

          auto const evicted {service.evict ({location})};
          ASSERT_TRUE (evicted.success())
            << fmt::format ("{}", evicted.at (location))
            ;

          EXPECT_FALSE (std::filesystem::exists (location.path()));

          EXPECT_EQ
            ( std::filesystem::status (remote).permissions()
              & Permissions::mask
            , example.permissions
            );

          EXPECT_EQ (read_file (remote), "content");

          auto const restored
            { wait_for_artifacts
              ( service
              , artifacts
              , std::chrono::seconds {5}
              )
            };

          ASSERT_TRUE (restored.success())
            << fmt::format ("{}", restored.at (location))
            ;
          EXPECT_EQ
            ( std::filesystem::status (location.path()).permissions()
              & Permissions::mask
            , example.permissions
            );

          EXPECT_EQ (read_file (location.path()), "content");
        }
      );

    service.finalize();
  }

  struct SpecialModeCase
  {
    std::string name;
    std::filesystem::perms bit {std::filesystem::perms::none};
    bool exporting{};
  };

  auto PrintTo (SpecialModeCase const& example, std::ostream* stream) -> void
  {
    *stream << example.name;
  }

  struct TieredStorageServiceSpecialMode
    : TieredStorageService
    , ::testing::WithParamInterface<SpecialModeCase>
  {};

  TEST_P (TieredStorageServiceSpecialMode, transfers_reject_special_mode_bits)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::error::failed::io::Read;
    using mcs::tiered_storage::service::result::Failed;
    using Permissions = std::filesystem::perms;

    auto const& example {GetParam()};
    auto const location {Path {mountpoint() / "data"}};
    auto const source { example.exporting
                      ? location.path()
                      : backing() / "data"
                      };
    auto const content {"artifact data"};

    write (source, content);
    std::filesystem::permissions
      ( source
      , Permissions::owner_read | Permissions::owner_write | example.bit
      );

    auto const retained
      { std::filesystem::status (source).permissions() & example.bit
      };

    if (  example.bit == Permissions::sticky_bit
       && retained == Permissions::none
       )
    {
      GTEST_SKIP() << "filesystem did not retain the sticky bit on " << source;
    }
    ASSERT_EQ (retained, example.bit);

    auto const persistence {Persistence {Persistent{}}};

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    if (example.exporting)
    {
      auto const produced {service.produced ({{location, persistence}})};

      ASSERT_TRUE (produced.success())
        << fmt::format ("{}", produced.at (location))
        ;
    }

    auto const results
      { example.exporting
        ? service.evict ({location})
        : wait_for_artifacts
          (service, {{location, persistence}}, std::chrono::seconds {5})
      };

    auto const failure {get_if<Failed> (results.at (location))};
    ASSERT_NE (failure, nullptr)
      << fmt::format ("{}", results.at (location))
      ;
    auto const read_failure {get_if<Read> (*failure)};
    ASSERT_NE (read_failure, nullptr) << failure->reason();
    EXPECT_EQ (read_failure->path(), location);
    EXPECT_EQ (read_failure->location(), source);
    EXPECT_NE
      ( read_failure->diagnostic().message().find
          ("setuid, setgid, and sticky mode bits are unsupported")
      , std::string::npos
      );
    EXPECT_TRUE
      ( std::filesystem::is_empty ( example.exporting
                                  ? backing()
                                  : mountpoint()
                                  )
      );
    EXPECT_EQ (read_file (source), content);

    service.abort();
  }

  INSTANTIATE_TEST_SUITE_P
    ( SpecialModeBits
    , TieredStorageServiceSpecialMode
    , ::testing::Values
      ( SpecialModeCase
        { .name = "ExportSetUid"
        , .bit = std::filesystem::perms::set_uid
        , .exporting = true
        }
      , SpecialModeCase
        { .name = "ExportSetGid"
        , .bit = std::filesystem::perms::set_gid
        , .exporting = true
        }
      , SpecialModeCase
        { .name = "ExportSticky"
        , .bit = std::filesystem::perms::sticky_bit
        , .exporting = true
        }
      , SpecialModeCase
        { .name = "ImportSetUid"
        , .bit = std::filesystem::perms::set_uid
        , .exporting = false
        }
      , SpecialModeCase
        { .name = "ImportSetGid"
        , .bit = std::filesystem::perms::set_gid
        , .exporting = false
        }
      , SpecialModeCase
        { .name = "ImportSticky"
        , .bit = std::filesystem::perms::sticky_bit
        , .exporting = false
        }
      )
    , ::testing::PrintToStringParamName{}
    );

  TEST_F (TieredStorageService, permission_failures_remove_staging_files)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::error::diagnostic::Code;
    using mcs::tiered_storage::service::error::failed::io::Write;
    using mcs::tiered_storage::service::result::Failed;
    using Permissions = std::filesystem::perms;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const cleanup
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            fail_next_fchmod.store (false);
            skip_next_fchmod.store (false);
          }
        )
      };

    auto const persistence {Persistence {Persistent{}}};
    auto const check_failure
      { [&]
        ( auto const& results
        , Path const& location
        , std::filesystem::path const& destination_root
        )
        {
          auto const failure {get_if<Failed> (results.at (location))};
          ASSERT_NE (failure, nullptr)
            << fmt::format ("{}", results.at (location))
            ;
          auto const write_failure {get_if<Write> (*failure)};
          ASSERT_NE (write_failure, nullptr) << failure->reason();
          EXPECT_EQ (write_failure->path(), location);
          EXPECT_EQ
            ( write_failure->location().parent_path()
            , destination_root
            );
          auto const code {get_if<Code> (write_failure->diagnostic())};
          ASSERT_NE (code, nullptr)
            << write_failure->diagnostic().message()
            ;
          EXPECT_EQ (code->native().value(), EPERM);
          EXPECT_NE (failure->reason().find ("fchmod"), std::string::npos);
        }
      };

    auto const imported {Path {mountpoint() / "imported"}};
    write (backing() / "imported", "backing data");

    fail_next_fchmod.store (true);

    auto const waited
      { wait_for_artifacts
        ( service, {{imported, persistence}}, std::chrono::seconds {5}
        )
      };

    std::invoke (check_failure, waited, imported, mountpoint());

    EXPECT_TRUE (std::filesystem::is_empty (mountpoint()));
    EXPECT_EQ (read_file (backing() / "imported"), "backing data");

    auto const recovered
      { wait_for_artifacts
        ( service, {{imported, persistence}}, std::chrono::seconds {5}
        )
      };
    ASSERT_TRUE (recovered.success())
      << fmt::format ("{}", recovered.at (imported))
      ;
    EXPECT_EQ (read_file (imported.path()), "backing data");

    auto const exported {Path {mountpoint() / "exported"}};
    write (exported.path(), "local data");

    fail_next_fchmod.store (true);

    ASSERT_TRUE (service.produced ({{exported, persistence}}).success());

    auto const evicted {service.evict ({exported})};

    std::invoke (check_failure, evicted, exported, backing());

    EXPECT_EQ (read_file (exported.path()), "local data");
    EXPECT_FALSE (std::filesystem::exists (backing() / "exported"));
    EXPECT_EQ
      ( std::ranges::distance
        ( std::filesystem::directory_iterator {backing()}
        )
      , 1
      );

    auto const retry {service.produced ({{exported, persistence}}, true)};
    ASSERT_TRUE (retry.success()) << fmt::format ("{}", retry.at (exported));

    auto const retried {service.evict ({exported})};
    ASSERT_TRUE (retried.success())
      << fmt::format ("{}", retried.at (exported))
      ;
    EXPECT_EQ (read_file (backing() / "exported"), "local data");

    auto const mismatch {Path {mountpoint() / "mismatch"}};
    write (mismatch.path(), "unchanged");
    std::filesystem::permissions
      ( mismatch.path()
      , Permissions::owner_read | Permissions::owner_write
        | Permissions::group_read
      );

    skip_next_fchmod.store (true);

    ASSERT_TRUE (service.produced ({{mismatch, persistence}}).success());

    auto const rejected {service.evict ({mismatch})};
    auto const failure {get_if<Failed> (rejected.at (mismatch))};
    ASSERT_NE (failure, nullptr)
      << fmt::format ("{}", rejected.at (mismatch))
      ;

    auto const write_failure {get_if<Write> (*failure)};
    ASSERT_NE (write_failure, nullptr) << failure->reason();
    EXPECT_EQ (write_failure->path(), mismatch);
    EXPECT_EQ (write_failure->location().parent_path(), backing());
    EXPECT_EQ
      ( write_failure->diagnostic().message()
      , "unable to preserve permissions: requested 0640, observed 0000"
      );

    EXPECT_EQ (read_file (mismatch.path()), "unchanged");

    EXPECT_FALSE (std::filesystem::exists (backing() / "mismatch"));
    EXPECT_EQ
      ( std::ranges::distance
        ( std::filesystem::directory_iterator {backing()}
        )
      , 2
      );

    service.abort();
  }

  TEST_F (TieredStorageService, empty_artifact_is_exported_and_reimported)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::Artifacts;
    using mcs::tiered_storage::service::result::Status;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "empty"}};
    auto const artifacts
      { Artifacts {{location, Persistence {Persistent{}}}}
      };
    write (location.path(), "");

    auto const produced {service.produced (artifacts)};
    ASSERT_NE (get_if<Status> (produced.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", produced.at (location))
      ;

    auto const evicted {service.evict ({location})};
    ASSERT_NE (get_if<Status> (evicted.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", evicted.at (location))
      ;

    EXPECT_EQ (std::filesystem::file_size (backing() / "empty"), 0UL);
    EXPECT_FALSE (std::filesystem::exists (location.path()));

    auto const restored
      { wait_for_artifacts (service, artifacts, std::chrono::seconds {2})
      };
    ASSERT_NE (get_if<Status> (restored.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", restored.at (location))
      ;
    EXPECT_EQ (std::filesystem::file_size (location.path()), 0UL);

    service.finalize();
  }

  TEST_F (TieredStorageService, transfers_with_nondefault_buffer_and_queues)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::configuration::transfer::BufferSize;
    using mcs::tiered_storage::service::Artifacts;
    using mcs::tiered_storage::service::Paths;
    using mcs::tiered_storage::service::result::Status;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          , Configuration::Tuning
            { .export_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {2UL}
                , .capacity = Capacity {1UL}
                }
            , .import_queue = QueueConfiguration
                { .number_of_threads = NumberOfThreads {3UL}
                , .capacity = Capacity {2UL}
                }
            , .transfer_buffer_size = BufferSize {31UL}
            }
          }
        }
      };

    auto content {std::string (1031UL, '\0')};
    auto const alphabet {std::string_view {"abcdefghijklmnopqrstuvwxyz"}};
    std::ranges::transform
      ( std::views::iota (0UL, content.size())
      , std::begin (content)
      , [alphabet] (auto const index) noexcept
        {
          return alphabet[index % alphabet.size()];
        }
      );

    auto entries {std::unordered_map<Path, Persistence>{}};
    auto path_values {std::unordered_set<Path>{}};

    std::ranges::for_each
      ( std::views::iota (0UL, 8UL)
      , [&] (auto const index)
        {
          auto const location {Path {mountpoint() / std::to_string (index)}};
          write (location.path(), content);
          entries.emplace (location, Persistence {Persistent{}});
          path_values.emplace (location);
        }
      );

    auto const artifacts {Artifacts {std::move (entries)}};
    auto const paths {Paths {path_values}};
    auto const produced {service.produced (artifacts)};

    std::ranges::for_each
      ( path_values
      , [&] (auto const& location)
        {
          EXPECT_NE (get_if<Status> (produced.at (location)), nullptr)
            << location.path() << ": "
            << fmt::format ("{}", produced.at (location))
            ;
        }
      );

    auto const evicted {service.evict (paths)};

    std::ranges::for_each
      ( path_values
      , [&] (auto const& location)
        {
          EXPECT_NE (get_if<Status> (evicted.at (location)), nullptr)
            << location.path() << ": "
            << fmt::format ("{}", evicted.at (location))
            ;
          EXPECT_EQ
            ( read_file (backing() / location.path().filename())
            , content
            );
          EXPECT_FALSE (std::filesystem::exists (location.path()));
        }
      );

    auto const restored
      { wait_for_artifacts (service, artifacts, std::chrono::seconds {5})
      };

    std::ranges::for_each
      ( path_values
      , [&] (auto const& location)
        {
          EXPECT_NE (get_if<Status> (restored.at (location)), nullptr)
            << location.path() << ": "
            << fmt::format ("{}", restored.at (location))
            ;
          EXPECT_EQ (read_file (location.path()), content);
        }
      );

    service.finalize();
  }

  TEST_F (TieredStorageService, concurrent_waits_share_a_pending_import)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;

    auto const content {std::string (16UL * 1024UL * 1024UL, 'x')};

    write (backing() / "remote", content);

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "remote"}};
    auto const timeout {std::chrono::seconds {5}};
    auto ready {std::barrier {8}};
    auto waits
      { std::vector<std::future<mcs::tiered_storage::service::Results>>{}
      };
    waits.reserve (8UL);

    std::generate_n
      ( std::back_inserter (waits)
      , 8UL
      , [&]
        {
          return std::async
            ( std::launch::async
            , [&]
              {
                ready.arrive_and_wait();

                return wait_for_artifacts
                  ( service
                  , {{location, Persistence {Persistent{}}}}
                  , timeout
                  );
              }
            );
        }
      );

    for (auto const index : std::views::iota (0UL, waits.size()))
    {
      auto const results {waits.at (index).get()};
      auto const status
        { get_if<mcs::tiered_storage::service::result::Status>
            ( results.at (location)
            )
        };
      ASSERT_NE (status, nullptr)
        << "Wait " << index + 1 << '/' << waits.size() << " ("
        << timeout.count() << " s deadline) for " << location.path()
        << ": "
        << fmt::format ("{}", results.at (location))
        ;
      EXPECT_TRUE
        ( is_state<mcs::tiered_storage::artifact::state::LocalAndBacking>
          ( status->state()
          )
        ) << fmt::format ("actual state: {}", status->state())
        ;
    }

    service.finalize();

    EXPECT_EQ (read_file (mountpoint() / "remote"), content);
  }

  TEST_F (TieredStorageService, completed_waits_release_their_executor)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Temporary;
    using mcs::tiered_storage::service::result::Status;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "temporary"}};
    auto const unknown {Path {mountpoint() / "unknown"}};
    auto const persistence {Persistence {Temporary{}}};
    write (location.path(), "temporary data");

    auto const produced {service.produced ({{location, persistence}})};
    ASSERT_NE (get_if<Status> (produced.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", produced.at (location))
      ;

    auto ready {std::barrier {2}};
    auto notifications
      { std::jthread
        { [&] (std::stop_token stop)
          {
            ready.arrive_and_wait();

            while (!stop.stop_requested())
            {
              std::ignore = service.evict ({unknown});
            }
          }
        }
      };

    ready.arrive_and_wait();

    std::ranges::for_each
      ( std::views::iota (0UL, 100UL)
      , [&] (auto const)
        {
          auto const results
            { wait_for_artifacts
              ( service
              , {{location, persistence}}
              , std::chrono::seconds {5}
              )
            };

          EXPECT_NE (get_if<Status> (results.at (location)), nullptr)
            << location.path() << ": "
            << fmt::format ("{}", results.at (location))
            ;
        }
      );

    notifications.request_stop();
    notifications.join();

    service.finalize();
  }

  TEST_F (TieredStorageService, missing_temporary_artifact_fails_immediately)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Temporary;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "missing"}};
    auto const results
      { wait_for_artifacts
        ( service
        , {{location, Persistence {Temporary{}}}}
        , std::chrono::milliseconds {1000}
        )
      };
    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::Unavailable>
          ( results.at (location)
          )
      , nullptr
      )
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
  }

  TEST_F (TieredStorageService, wait_copies_artifacts_before_first_resume)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Temporary;
    using mcs::tiered_storage::service::Artifacts;
    using mcs::tiered_storage::service::result::Unavailable;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "missing"}};
    auto artifacts {Artifacts {{location, Persistence {Temporary{}}}}};

    auto context {asio::io_context{}};

    auto operation
      { service.wait
        ( artifacts
        , CorrelationID {"default"}
        , std::chrono::milliseconds {0}
        )
      };

    auto const replacement {Path {mountpoint() / "replacement"}};
    artifacts = Artifacts {{replacement, Persistence {Temporary{}}}};

    auto future
      { asio::co_spawn
        ( context
        , std::move (operation)
        , asio::use_future
        )
      };

    std::ignore = context.run();

    auto const results {future.get()};

    EXPECT_NE (get_if<Unavailable> (results.at (location)), nullptr)
      << location.path() << ": "
      << fmt::format ("{}", results.at (location))
      ;
  }

  TEST_F (TieredStorageService, wait_timeout_is_reported)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "missing"}};
    auto const results
      { wait_for_artifacts
        ( service
        , {{location, Persistence {Persistent{}}}}
        , std::chrono::milliseconds {10}
        )
      };
    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::TimedOut>
          ( results.at (location)
          )
      , nullptr
      ) << location.path() << ": "
        << fmt::format ("{}", results.at (location))
      ;
  }

  TEST_F (TieredStorageService, cancel_preserves_completed_and_other_waits)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::artifact::persistence::Temporary;
    using mcs::tiered_storage::service::result::Status;
    using mcs::tiered_storage::service::result::Unavailable;
    using mcs::tiered_storage::service::wait::AlreadyRequested;
    using mcs::tiered_storage::service::wait::NotPending;
    using mcs::tiered_storage::service::wait::Requested;
    using std::chrono::milliseconds;

    auto gate_storage {std::optional<ReadGate>{}};
    auto service
      { Service
        { Configuration {Mountpoint {mountpoint()}, Backing {backing()}}
        }
      };

    auto const local {Path {mountpoint() / "local"}};
    auto const shared {Path {mountpoint() / "shared"}};
    auto const temporary {Persistence {Temporary{}}};
    auto const persistent {Persistence {Persistent{}}};
    write (local.path(), "ready");
    write (backing() / "shared", "available");
    ASSERT_TRUE (service.produced ({{local, temporary}}).success());

    auto context {asio::io_context{}};
    auto& gate {gate_storage.emplace()};
    auto const release
      { mcs::nonstd::make_scope_exit
        ( [&]() noexcept
          {
            gate.release();
          }
        )
      };

    auto const label {CorrelationID {"workflow/task"}};
    auto first
      { asio::co_spawn
        ( context
        , service.wait
          ( {{local, temporary}, {shared, persistent}}
          , label
          , milliseconds::max()
          )
        , asio::use_future
        )
      };
    auto second
      { asio::co_spawn
        ( context
        , service.wait ({{shared, persistent}}, label, milliseconds {5000})
        , asio::use_future
        )
      };

    std::ignore = context.poll();

    ASSERT_TRUE (gate.wait_until_entered());

    auto const waits {service.list_wait()};
    ASSERT_EQ (waits.size(), 2UL);

    auto const cancelled
      { std::ranges::find_if
        ( waits
        , [] (auto const& wait) noexcept
          {
            return wait.requested_count() == 2UL;
          }
        )
      };
    ASSERT_NE (cancelled, waits.end());
    EXPECT_NE (waits.front().id().value(), waits.back().id().value());
    EXPECT_EQ (cancelled->correlation_id().value(), label.value());
    EXPECT_FALSE (cancelled->timeout().has_value());
    ASSERT_EQ (cancelled->pending().size(), 1UL);
    EXPECT_TRUE (cancelled->pending().contains (shared));

    auto const requested {service.cancel (cancelled->id())};
    EXPECT_NE (std::get_if<Requested> (&requested), nullptr);

    auto const repeated {service.cancel (cancelled->id())};
    EXPECT_NE (std::get_if<AlreadyRequested> (&repeated), nullptr);

    gate.release();

    std::ignore = context.run();

    auto const result {first.get()};
    EXPECT_NE (get_if<Status> (result.at (local)), nullptr);

    auto const unavailable {get_if<Unavailable> (result.at (shared))};
    ASSERT_NE (unavailable, nullptr);
    EXPECT_EQ (unavailable->type(), "wait_cancelled");
    EXPECT_EQ (unavailable->reason(), "wait was cancelled");
    EXPECT_TRUE (second.get().success());
    EXPECT_TRUE (service.list_wait().empty());

    auto const completed {service.cancel (cancelled->id())};
    EXPECT_NE (std::get_if<NotPending> (&completed), nullptr);
  }

  TEST_F (TieredStorageService, wait_rejects_out_of_range_timeouts)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::service::Artifacts;
    using std::chrono::milliseconds;
    using std::chrono::steady_clock;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const location {Path {mountpoint() / "missing"}};
    auto const artifacts {Artifacts {{location, Persistence {Persistent{}}}}};
    auto const remaining
      { std::chrono::duration_cast<milliseconds>
          (steady_clock::time_point::max() - steady_clock::now())
      };
    auto const timeouts
      { std::array
        { milliseconds {-1}
        , remaining + milliseconds {1}
        , milliseconds::max() - milliseconds {1}
        }
      };

    std::ranges::for_each
      ( timeouts
      , [&] (milliseconds timeout)
        {
          SCOPED_TRACE (timeout.count());
          mcs::testing::require_exception
            ( [&]
              {
                std::ignore = wait_for_artifacts (service, artifacts, timeout);
              }
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ("wait timeout must be non-negative and fit the steady clock")
            );
        }
      );
  }

  TEST_F (TieredStorageService, status_reports_each_requested_location)
  {
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::persistence::Temporary;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    auto const known {Path {mountpoint() / "known"}};
    auto const unknown {Path {mountpoint() / "unknown"}};
    write (mountpoint() / "known", "data");

    std::ignore = service.produced ({{known, Persistence {Temporary{}}}});

    auto const results {service.status ({known, unknown})};
    EXPECT_EQ (results.size(), 2UL);

    auto const status
      { get_if<mcs::tiered_storage::service::result::Status>
          ( results.at (known)
          )
      };
    ASSERT_NE (status, nullptr)
      << known.path() << ": "
      << fmt::format ("{}", results.at (known))
      ;
    EXPECT_EQ (status->path(), known);
    EXPECT_NE
      ( get_if<mcs::tiered_storage::service::result::Unknown>
          ( results.at (unknown)
          )
      , nullptr
      ) << unknown.path() << ": "
        << fmt::format ("{}", results.at (unknown))
      ;
  }

  TEST_F (TieredStorageService, canonical_duplicate_locations_are_rejected)
  {
    using mcs::tiered_storage::artifact::Path;
    using MustNotContainDuplicates = mcs::tiered_storage::service::batch::error::MustNotContainDuplicates;

    auto service
      { Service
        { Configuration
          { Mountpoint {mountpoint()}
          , Backing {backing()}
          }
        }
      };

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = service.status
            ( { Path {mountpoint() / "artifact"}
              , Path {mountpoint() / "." / "artifact"}
              }
            );
        }
      , mcs::testing::assert_type_and_what<MustNotContainDuplicates>
          ( "artifact batch contains duplicate paths"
          )
      );
  }

  TEST_F (TieredStorageService, zero_import_threads_are_rejected)
  {
    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = Service
            { Configuration
              { Mountpoint {mountpoint()}
              , Backing {backing()}
              , Configuration::Tuning
                { .export_queue = QueueConfiguration
                    { .number_of_threads = NumberOfThreads {1UL}
                    , .capacity = Capacity {64UL}
                    }
                , .import_queue = QueueConfiguration
                    { .number_of_threads = NumberOfThreads {0UL}
                    , .capacity = Capacity {64UL}
                    }
                }
              }
            };
        }
      , mcs::testing::assert_type_and_what<NumberOfThreadsMustBePositive>
          ( "work queue thread count must be positive"
          )
      );
  }

  TEST_F (TieredStorageService, zero_export_queue_capacity_is_rejected)
  {
    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = Service
            { Configuration
              { Mountpoint {mountpoint()}
              , Backing {backing()}
              , Configuration::Tuning
                { .export_queue = QueueConfiguration
                    { .number_of_threads = NumberOfThreads {1UL}
                    , .capacity = Capacity {0UL}
                    }
                , .import_queue = QueueConfiguration
                    { .number_of_threads = NumberOfThreads {0UL}
                    , .capacity = Capacity {64UL}
                    }
                }
              }
            };
        }
      , mcs::testing::assert_type_and_what<CapacityMustBePositive>
          ( "work queue maximum queued elements must be positive"
          )
      );
  }

  TEST_F (TieredStorageService, zero_import_queue_capacity_is_rejected)
  {
    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = Service
            { Configuration
              { Mountpoint {mountpoint()}
              , Backing {backing()}
              , Configuration::Tuning
                { .export_queue = QueueConfiguration
                    { .number_of_threads = NumberOfThreads {1UL}
                    , .capacity = Capacity {64UL}
                    }
                , .import_queue = QueueConfiguration
                    { .number_of_threads = NumberOfThreads {1UL}
                    , .capacity = Capacity {0UL}
                    }
                }
              }
            };
        }
      , mcs::testing::assert_type_and_what<CapacityMustBePositive>
          ( "work queue maximum queued elements must be positive"
          )
      );
  }
}
