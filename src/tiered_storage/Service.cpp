// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <artifact/detail/StateFactory.hpp>
#include <asio/any_io_executor.hpp>
#include <asio/awaitable.hpp>
#include <asio/co_spawn.hpp>
#include <asio/post.hpp>
#include <asio/redirect_error.hpp>
#include <asio/steady_timer.hpp>
#include <asio/strand.hpp>
#include <asio/this_coro.hpp>
#include <asio/thread_pool.hpp>
#include <asio/use_awaitable.hpp>
#include <cassert>
#include <chrono>
#include <concepts>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <fcntl.h>
#include <filesystem>
#include <fmt/format.h>
#include <functional>
#include <iterator>
#include <limits>
#include <linux/fs.h>
#include <list>
#include <mcs/nonstd/scope/exit.hpp>
#include <mcs/tiered_storage/Configuration.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/service/Artifacts.hpp>
#include <mcs/tiered_storage/service/Paths.hpp>
#include <mcs/tiered_storage/service/Results.hpp>
#include <mcs/tiered_storage/service/error/conflict/Artifact.hpp>
#include <mcs/tiered_storage/service/error/conflict/Exists.hpp>
#include <mcs/tiered_storage/service/error/failed/Export.hpp>
#include <mcs/tiered_storage/service/error/failed/IO.hpp>
#include <mcs/tiered_storage/service/error/failed/Unbacked.hpp>
#include <mcs/tiered_storage/service/error/failed/Unexpected.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Close.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Read.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Remove.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Write.hpp>
#include <mcs/tiered_storage/service/error/invalid/Argument.hpp>
#include <mcs/tiered_storage/service/error/invalid/Validation.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Aborted.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Artifact.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Backing.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Cancelled.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Closed.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Persistence.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Transition.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Unknown.hpp>
#include <mcs/tiered_storage/service/result/Status.hpp>
#include <mcs/util/FMT/STD/exception.hpp>
#include <mcs/util/FMT/print_noexcept.hpp>
#include <mcs/util/buffer/Bytes.hpp>
#include <mcs/util/not_null.hpp>
#include <mcs/util/syscall/Error.hpp>
#include <mcs/util/syscall/close.hpp>
#include <mcs/util/syscall/fchmod.hpp>
#include <mcs/util/syscall/fstat.hpp>
#include <mcs/util/syscall/fstatat.hpp>
#include <mcs/util/syscall/ftruncate.hpp>
#include <mcs/util/syscall/getpid.hpp>
#include <mcs/util/syscall/getrandom.hpp>
#include <mcs/util/syscall/linkat.hpp>
#include <mcs/util/syscall/mkdirat.hpp>
#include <mcs/util/syscall/open.hpp>
#include <mcs/util/syscall/openat.hpp>
#include <mcs/util/syscall/read_retrying_on_interrupt.hpp>
#include <mcs/util/syscall/renameat2.hpp>
#include <mcs/util/syscall/statx.hpp>
#include <mcs/util/syscall/unlinkat.hpp>
#include <mcs/util/syscall/write_retrying_on_interrupt.hpp>
#include <mcs/util/try_make_steady_clock_deadline.hpp>
#include <memory>
#include <mutex>
#include <optional>
#include <ranges>
#include <service/detail/BatchAccess.hpp>
#include <service/detail/ResultFactory.hpp>
#include <stdexcept>
#include <string>
#include <sys/stat.h>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

namespace mcs::tiered_storage
{
  namespace
  {
    namespace publication
    {
      struct Rename{};
      struct Anonymous{};
      struct NamedLink{};
      struct Unsupported{};
    }

    using Publication
      = std::variant< publication::Rename
                    , publication::Anonymous
                    , publication::NamedLink
                    , publication::Unsupported
                    >
      ;

    struct PublicationCache
    {
      std::mutex guard;
      std::unordered_map<std::uint64_t, Publication> mounts;
      std::unordered_map<dev_t, Publication> devices;
    };
  }

  struct Service::Implementation
  {
    explicit Implementation (Configuration);

    ~Implementation() noexcept;
    Implementation (Implementation const&) = delete;
    auto operator= (Implementation const&) -> Implementation& = delete;
    Implementation (Implementation&&) = delete;
    auto operator= (Implementation&&) -> Implementation& = delete;

    [[nodiscard]] auto produced
      ( service::Artifacts const&
      , bool retry
      ) -> service::Results
      ;
    [[nodiscard]] auto evict
      ( service::Paths const&
      ) -> service::Results
      ;
    [[nodiscard]] auto forget (service::Paths const&) -> service::Results;
    [[nodiscard]] auto wait
      ( service::Artifacts
      , service::wait::CorrelationID
      , std::chrono::milliseconds
      ) -> asio::awaitable<service::Results>
      ;
    [[nodiscard]] auto list_wait() const -> std::vector<service::wait::Status>;
    [[nodiscard]] auto cancel
      ( service::wait::ID const&
      ) -> service::wait::CancellationResult
      ;
    [[nodiscard]] auto status
      ( service::Paths const&
      ) const -> service::Results
      ;
    [[nodiscard]] auto list() const -> service::Results;

    auto finalize() -> void;
    auto abort() noexcept -> void;

  private:
    struct ResolvedArtifact
    {
      artifact::Path absolute_path;
      std::filesystem::path relative_path;
    };

    struct WorkItem;
    using WorkItemIterator = std::list<WorkItem>::iterator;

    struct WorkItem
    {
    public:
      explicit WorkItem (ResolvedArtifact);

      [[nodiscard]] auto resolved_artifact
        (
        ) const noexcept -> ResolvedArtifact const&
        ;
      [[nodiscard]] auto relative_path
        (
        ) const noexcept -> std::filesystem::path const&
        ;
      [[nodiscard]] auto absolute_path
        (
        ) const noexcept -> artifact::Path const&
        ;

      struct Hash
      {
        using is_transparent = void;

        [[nodiscard]] auto operator()
          ( WorkItemIterator
          ) const noexcept -> std::size_t
          ;
        [[nodiscard]] auto operator()
          ( std::filesystem::path const&
          ) const noexcept -> std::size_t
          ;
      };

      struct Equal
      {
        using is_transparent = void;

        [[nodiscard]] auto operator()
          ( WorkItemIterator
          , WorkItemIterator
          ) const noexcept -> bool
          ;
        [[nodiscard]] auto operator()
          ( WorkItemIterator
          , std::filesystem::path const&
          ) const noexcept -> bool
          ;
        [[nodiscard]] auto operator()
          ( std::filesystem::path const&
          , WorkItemIterator
          ) const noexcept -> bool
          ;
      };

    private:
      ResolvedArtifact _artifact;

      friend struct Hash;
      friend struct Equal;
    };

    template<typename Operation, typename Record>
      auto process_transfer
        ( WorkItem const&
        , Operation&&
        , Record&&
        ) -> void
        ;

    auto process_export (WorkItem const&) -> void;
    auto process_import (WorkItem const&) -> void;

    auto notify_waiters() -> void;
    [[nodiscard]] auto is_abort_requested() const -> bool;
    [[nodiscard]] auto begin_operation() -> bool;
    auto finish_operations (std::size_t) noexcept -> void;

    struct WaitSignal
    {
    public:
      explicit WaitSignal (asio::any_io_executor);

      [[nodiscard]] auto get_executor() const noexcept -> asio::strand<asio::any_io_executor> const&;
      auto expires_at (std::chrono::steady_clock::time_point) -> void;
      [[nodiscard]] auto wait() -> asio::awaitable<void>;

    private:
      asio::strand<asio::any_io_executor> _strand;
      asio::steady_timer _timer;
    };

    struct PendingWait
    {
      std::shared_ptr<WaitSignal> signal;
      service::wait::CorrelationID correlation_id;
      std::chrono::steady_clock::time_point started;
      std::chrono::milliseconds timeout;
      std::size_t requested_count;
      service::wait::Status::Pending pending;
      bool cancelled {false};
    };

    static auto notify_waiter (std::shared_ptr<WaitSignal> const&) -> void;

    [[nodiscard]] auto wait_on_signal
      ( service::Artifacts
      , service::wait::CorrelationID
      , std::shared_ptr<WaitSignal>
      , std::chrono::milliseconds
      ) -> asio::awaitable<service::Results>
      ;

    template<auto Process>
      struct WorkQueue
    {
    public:
      WorkQueue ( configuration::work_queue::Configuration
                , util::not_null<Implementation>
                );

      auto stop_workers() -> void;

      [[nodiscard]] auto enqueue
        ( WorkItem&&
        ) -> std::optional<service::error::unavailable::Aborted>
        ;

      [[nodiscard]] auto try_enqueue
        ( WorkItem&&
        ) -> std::optional<service::error::unavailable::Aborted>
        ;

      template<typename Prepare>
        [[nodiscard]] auto enqueue_retry
          ( WorkItem&&
          , Prepare&&
          ) -> service::Result
          ;

      [[nodiscard]] auto take_failure
        ( std::filesystem::path const&
        ) -> std::optional<service::Result>
        ;
      auto clear_failure (std::filesystem::path const&) -> void;
      auto set_failure (std::filesystem::path const&, service::Result) -> void;

      [[nodiscard]] auto request_abort() -> std::size_t;

    private:
      template<typename Lock>
        [[nodiscard]] auto schedule
          ( WorkItem&&
          , Lock const&
          ) -> std::optional<service::error::unavailable::Aborted>
          ;

      configuration::work_queue::Configuration _configuration;
      util::not_null<Implementation> _service;
      std::mutex _guard;
      std::condition_variable _queue_available;
      bool _abort_requested {false};
      std::list<WorkItem> _work_items;
      std::unordered_set
        < WorkItemIterator
        , WorkItem::Hash
        , WorkItem::Equal
        > _scheduled
        ;
      std::unordered_set
        < WorkItemIterator
        , WorkItem::Hash
        , WorkItem::Equal
        > _queued
        ;
      std::unordered_map
        < WorkItemIterator
        , service::Result
        , WorkItem::Hash
        , WorkItem::Equal
        > _failures
        ;
      asio::thread_pool _pool;
    };

    Configuration _configuration;
    PublicationCache _publication;
    mutable std::mutex _metadata_guard;
    std::condition_variable _service_state_changed;
    std::unordered_map
      < std::filesystem::path
      , service::result::Status
      > _states;
    std::unordered_map<std::filesystem::path, std::unique_ptr<std::mutex>>
      _local_artifact_guards;
    std::size_t _active_productions {0UL};
    std::size_t _pending_operations {0UL};
    bool _production_admission_closed {false};
    bool _abort_requested {false};
    bool _abort_completed {false};
    std::string _wait_instance;
    std::uint64_t _next_wait {0};
    mutable std::mutex _waiters_guard;
    std::unordered_map<std::string, PendingWait*> _waiters;
    WorkQueue<&Implementation::process_export> _export_queue;
    WorkQueue<&Implementation::process_import> _import_queue;

    [[nodiscard]] auto snapshot
      ( ResolvedArtifact const&
      ) const -> std::optional<service::result::Status>
      ;
    [[nodiscard]] auto commit
      ( ResolvedArtifact const&
      , service::Result
      ) -> service::Result
      ;
    auto record_export_result (WorkItem const&, service::Result) -> void;

    [[nodiscard]] auto resolve_artifact
      ( artifact::Path const&
      ) const -> ResolvedArtifact
      ;
    auto reject_symlinks_in_artifact_path
      ( ResolvedArtifact const&
      ) const -> void
      ;
    [[nodiscard]] auto local_artifact_guard
      ( std::filesystem::path const&
      ) -> std::mutex&
      ;
    [[nodiscard]] auto produced_one
      ( artifact::Path const&
      , artifact::Persistence
      ) -> service::Result
      ;
    [[nodiscard]] auto retry_produced_one
      ( artifact::Path const&
      , artifact::Persistence
      ) -> service::Result
      ;
    [[nodiscard]] auto evict_one
      ( artifact::Path const&
      ) -> service::Result
      ;
    [[nodiscard]] auto forget_one (artifact::Path const&) -> service::Result;
    [[nodiscard]] auto try_wait_one
      ( artifact::Path const&
      , artifact::Persistence
      , std::optional<ResolvedArtifact>&
      , PendingWait const&
      ) -> std::optional<service::Result>
      ;
  };

  Service::Implementation::WorkItem::WorkItem
    ( ResolvedArtifact artifact
    )
      : _artifact {std::move (artifact)}
  {}

  auto Service::Implementation::WorkItem::resolved_artifact
    (
    ) const noexcept -> ResolvedArtifact const&
  {
    return _artifact;
  }

  auto Service::Implementation::WorkItem::relative_path
    (
    ) const noexcept -> std::filesystem::path const&
  {
    return _artifact.relative_path;
  }

  auto Service::Implementation::WorkItem::absolute_path
    (
    ) const noexcept -> artifact::Path const&
  {
    return _artifact.absolute_path;
  }

  auto Service::Implementation::WorkItem::Hash::operator()
    ( WorkItemIterator item
    ) const noexcept -> std::size_t
  {
    return this->operator() (item->_artifact.relative_path);
  }

  auto Service::Implementation::WorkItem::Hash::operator()
    ( std::filesystem::path const& path
    ) const noexcept -> std::size_t
  {
    return std::hash<std::filesystem::path>{} (path);
  }

  auto Service::Implementation::WorkItem::Equal::operator()
    ( WorkItemIterator left
    , WorkItemIterator right
    ) const noexcept -> bool
  {
    return this->operator() (left, right->_artifact.relative_path);
  }

  auto Service::Implementation::WorkItem::Equal::operator()
    ( WorkItemIterator left
    , std::filesystem::path const& right
    ) const noexcept -> bool
  {
    return left->_artifact.relative_path == right;
  }

  auto Service::Implementation::WorkItem::Equal::operator()
    ( std::filesystem::path const& left
    , WorkItemIterator right
    ) const noexcept -> bool
  {
    return this->operator() (right, left);
  }

  template<auto Process>
    Service::Implementation::WorkQueue<Process>::WorkQueue
      ( configuration::work_queue::Configuration configuration
      , util::not_null<Implementation> service
      )
        : _configuration {std::move (configuration)}
        , _service {service}
        , _pool {_configuration.number_of_threads.value()}
  {}

  template<auto Process>
    auto Service::Implementation::WorkQueue<Process>::stop_workers() -> void
  {
    _pool.stop();
    _pool.join();

    auto const lock {std::scoped_lock {_guard}};

    _queued.clear();
    _scheduled.clear();
    _failures.clear();
    _work_items.clear();
  }

  template<auto Process>
    auto Service::Implementation::WorkQueue<Process>::enqueue
      ( WorkItem&& item
      ) -> std::optional<service::error::unavailable::Aborted>
  {
    auto lock {std::unique_lock {_guard}};

    _queue_available.wait
      ( lock
      , [&]
        {
          return _abort_requested
            || _scheduled.contains (item.relative_path())
            || _queued.size() < _configuration.capacity.value()
            ;
        }
      );

    if (_abort_requested)
    {
      return service::detail::ErrorFactory::make
        < service::error::unavailable::Aborted
        >();
    }

    if (_scheduled.contains (item.relative_path()))
    {
      return {};
    }

    return schedule (std::move (item), lock);
  }

  template<auto Process>
    auto Service::Implementation::WorkQueue<Process>::try_enqueue
      ( WorkItem&& item
      ) -> std::optional<service::error::unavailable::Aborted>
  {
    auto const lock {std::scoped_lock {_guard}};

    if (_abort_requested)
    {
      return service::detail::ErrorFactory::make
        <service::error::unavailable::Aborted
        >();
    }

    if (_scheduled.contains (item.relative_path()))
    {
      return {};
    }

    if (_queued.size() < _configuration.capacity.value())
    {
      return schedule (std::move (item), lock);
    }

    return {};
  }

  template<auto Process>
    template<typename Prepare>
      auto Service::Implementation::WorkQueue<Process>::enqueue_retry
        ( WorkItem&& item
        , Prepare&& prepare
        ) -> service::Result
  {
    using service::detail::ResultFactory;

    // A failed worker can publish its state before releasing its queue
    // entry. Wait without the artifact mutex, then recheck both locks.
    //
    while (true)
    {
      {
        auto lock {std::unique_lock {_guard}};
        _queue_available.wait
          ( lock
          , [&]
            {
              return _abort_requested
                || (  !_scheduled.contains (item.relative_path())
                   && _queued.size() < _configuration.capacity.value()
                   )
                ;
            }
          );
        if (_abort_requested)
        {
          return ResultFactory::make_error
            < service::error::unavailable::Aborted
            >();
        }
      }

      auto const artifact_lock
        { std::scoped_lock
          { _service->local_artifact_guard (item.relative_path())
          }
        };
      auto const queue_lock {std::scoped_lock {_guard}};
      if (_abort_requested)
      {
        return ResultFactory::make_error
          < service::error::unavailable::Aborted
          >();
      }
      if ( _scheduled.contains (item.relative_path())
        || _queued.size() >= _configuration.capacity.value()
         )
      {
        continue;
      }

      return std::invoke
        ( std::forward<Prepare> (prepare)
        , [&] (service::Result outcome) -> service::Result
          {
            auto const artifact {item.resolved_artifact()};
            if (auto aborted {schedule (std::move (item), queue_lock)})
            {
              return ResultFactory::make (std::move (*aborted));
            }
            auto result {_service->commit (artifact, std::move (outcome))};
            if ( auto failure {_failures.find (artifact.relative_path)}
               ; failure != std::end (_failures)
               )
            {
              std::ignore = _failures.erase (failure);
            }
            return result;
          }
        );
    }
  }

  template<auto Process>
    template<typename Lock>
      auto Service::Implementation::WorkQueue<Process>::schedule
        ( WorkItem&& item
        , Lock const& schedule_lock
        ) -> std::optional<service::error::unavailable::Aborted>
  {
    std::ignore = schedule_lock;

    assert (!_abort_requested);
    assert (!_scheduled.contains (item.relative_path()));

    if (!_service->begin_operation())
    {
      return service::detail::ErrorFactory::make
        < service::error::unavailable::Aborted
        >();
    }

    try
    {
      auto const failure {_failures.find (item.relative_path())};
      auto const work_item
        { failure == std::end (_failures)
        ? _work_items.emplace (std::end (_work_items), std::move (item))
        : failure->first
        };

      auto rollback
        { nonstd::make_scope_exit
          ( [&]() noexcept
            {
              _queued.erase (work_item);
              _scheduled.erase (work_item);

              if (failure == std::end (_failures))
              {
                _work_items.erase (work_item);
              }
            }
          )
        };

      _scheduled.emplace (work_item);
      _queued.emplace (work_item);

      asio::post
        ( _pool
        , [this, work_item]
          {
            {
              auto const lock {std::scoped_lock {_guard}};

              if (_queued.erase (work_item) == 0UL)
              {
                return;
              }

              _queue_available.notify_all();
            }

            auto const completed
              { nonstd::make_scope_exit
                ( [&]() noexcept
                  {
                    {
                      auto const lock {std::scoped_lock {_guard}};

                      _scheduled.erase (work_item);

                      if ( !_abort_requested
                        && !_failures.contains (work_item)
                         )
                      {
                        _work_items.erase (work_item);
                      }
                      _queue_available.notify_all();
                    }

                    _service->finish_operations (1UL);
                  }
                )
              };

            _service->notify_waiters();

            std::invoke (Process, _service.get(), *work_item);
          }
        );

      rollback.release();
    }
    catch (...)
    {
      _service->finish_operations (1UL);
      _queue_available.notify_all();

      throw;
    }

    _queue_available.notify_all();

    return {};
  }

  template<auto Process>
    auto Service::Implementation::WorkQueue<Process>::take_failure
      ( std::filesystem::path const& path
      ) -> std::optional<service::Result>
  {
    auto const lock {std::scoped_lock {_guard}};

    if ( auto const failure {_failures.find (path)}
       ; failure != std::end (_failures)
       )
    {
      auto error {std::move (failure->second)};
      auto const item {failure->first};

      _failures.erase (failure);

      if (!_abort_requested && !_scheduled.contains (item))
      {
        _work_items.erase (item);
      }

      return error;
    }

    return {};
  }

  template<auto Process>
    auto Service::Implementation::WorkQueue<Process>::clear_failure
      ( std::filesystem::path const& path
      ) -> void
  {
    std::ignore = take_failure (path);
  }

  template<auto Process>
    auto Service::Implementation::WorkQueue<Process>::set_failure
      ( std::filesystem::path const& path
      , service::Result error
      ) -> void
  {
    auto const lock {std::scoped_lock {_guard}};

    if ( auto const scheduled {_scheduled.find (path)}
       ; scheduled != std::end (_scheduled)
       )
    {
      _failures.insert_or_assign (*scheduled, std::move (error));

      return;
    }

    throw std::logic_error
      { "cannot record a failure for an unscheduled work item"
      };
  }

  template<auto Process>
    auto Service::Implementation::WorkQueue<Process>::request_abort
      (
      ) -> std::size_t
  {
    auto const lock {std::scoped_lock {_guard}};

    _abort_requested = true;

    auto const dropped {_queued.size()};

    std::ranges::for_each
      ( _queued
      , [&] (WorkItemIterator item)
        {
          _scheduled.erase (item);
        }
      );

    // Posted callbacks retain their iterators until the pool has
    // stopped.
    //
    _queued.clear();
    _failures.clear();

    _queue_available.notify_all();

    return dropped;
  }

  namespace
  {
    namespace state
    {
      template<typename Queried>
        [[nodiscard]] auto is (artifact::State const& value) -> bool
      {
        return value.visit
          ( util::overloaded
            { [] (Queried const&) noexcept
              {
                return true;
              }
            , [] (auto const&) noexcept
              {
                return false;
              }
            }
          );
      }
    }

    namespace persistence
    {
      template<typename Queried>
        [[nodiscard]] auto is (artifact::Persistence const& value) -> bool
      {
        return value.visit
          ( util::overloaded
            { [] (Queried const&) noexcept
              {
                return true;
              }
            , [] (auto const&) noexcept
              {
                return false;
              }
            }
          );
      }
    }

    [[nodiscard]] auto same_persistence
      ( artifact::Persistence const& left
      , artifact::Persistence const& right
      ) -> bool
    {
      return persistence::is<artifact::persistence::Persistent> (left)
        == persistence::is<artifact::persistence::Persistent> (right)
        ;
    }

    template<typename Type, typename... Alternatives>
      concept is_any_of = (std::same_as<Type, Alternatives> || ...);

    [[nodiscard]] auto reject_if_symlink
      ( struct stat const& status
      , artifact::Path const& path
      , std::filesystem::path const& location
      ) -> std::optional<service::error::invalid::Validation>
    {
      if (S_ISLNK (status.st_mode))
      {
        using service::detail::ErrorFactory;

        return ErrorFactory::make<service::error::invalid::Validation>
          ( path
          , location
          , ErrorFactory::make<service::error::invalid::validation::Violation>
            ( ErrorFactory::make<service::error::invalid::validation::Symlink>()
            )
          );
      }

      return {};
    }

    namespace state
    {
      struct Eviction
      {
        service::Result outcome;
        bool remove_local {false};
      };

      namespace
      {
        auto reject_if_temporary
          ( service::result::Status const& status
          , artifact::Path const& path
          ) -> std::optional<service::error::unavailable::Persistence>
        {
          if ( persistence::is<artifact::persistence::Temporary>
                 ( status.persistence()
                 )
             )
          {
            return service::detail::ErrorFactory::make
              < service::error::unavailable::Persistence
              >
                ( path
                , status.persistence()
                , artifact::Persistence {artifact::persistence::Persistent{}}
                );
          }

          return {};
        }
      }

      auto produced
        ( artifact::Path const& path
        , artifact::Persistence persistence
        , std::optional<service::result::Status> const& existing
        ) -> service::Result
      {
        using artifact::detail::StateFactory;
        using service::detail::ErrorFactory;
        using service::detail::ResultFactory;

        auto requested
          { service::detail::ResultFactory::make_status
            ( path
            , persistence
            , persistence::is<artifact::persistence::Persistent>
                ( persistence
                )
              ? StateFactory::make (artifact::state::LocalDirty{})
              : StateFactory::make (artifact::state::LocalTemporary{})
            )
          };

        if (!existing)
        {
          return ResultFactory::make (requested);
        }

        if (  same_persistence (existing->persistence(), persistence)
           && !state::is<artifact::state::Released> (existing->state())
           )
        {
          return ResultFactory::make (*existing);
        }

        return ResultFactory::make
          ( ErrorFactory::make<service::error::conflict::Artifact>
              ( path
              , *existing
              , std::move (requested)
              )
          );
      }

      auto start_export
        ( service::result::Status const& status
        , artifact::Path const& path
        ) -> service::Result
      {
        using artifact::detail::StateFactory;
        using service::detail::ErrorFactory;
        using service::detail::ResultFactory;

        if (auto rejection {reject_if_temporary (status, path)})
        {
          return ResultFactory::make (std::move (*rejection));
        }

        auto const target {StateFactory::make (artifact::state::Copying{})};

        return status.state().visit
          ( util::overloaded
            { [&] (artifact::state::LocalDirty const&) -> service::Result
              {
                return ResultFactory::make
                  ( service::detail::ResultFactory::make_status
                    ( status.path()
                    , status.persistence()
                    , target
                    )
                  );
              }
            , [&] ( is_any_of
                    < artifact::state::Copying
                    , artifact::state::LocalAndBacking
                    > auto const&
                  ) -> service::Result
              {
                return ResultFactory::make (status);
              }
            , [&] ( is_any_of
                    < artifact::state::LocalTemporary
                    , artifact::state::Released
                    , artifact::state::ExportFailed
                    , artifact::state::BackingOnly
                    > auto const&
                  ) -> service::Result
              {
                return ResultFactory::make
                  ( ErrorFactory::make<service::error::unavailable::Transition>
                    ( path
                    , status
                    , target
                    )
                  );
              }
            }
          );
      }

      auto complete_export
        ( service::result::Status const& status
        , artifact::Path const& path
        ) -> service::Result
      {
        using artifact::detail::StateFactory;
        using service::detail::ErrorFactory;
        using service::detail::ResultFactory;

        if (auto rejection {reject_if_temporary (status, path)})
        {
          return ResultFactory::make (std::move (*rejection));
        }

        auto const target
          { StateFactory::make (artifact::state::LocalAndBacking{})
          };

        return status.state().visit
          ( util::overloaded
            { [&] (artifact::state::Copying const&) -> service::Result
              {
                return ResultFactory::make
                  ( service::detail::ResultFactory::make_status
                    ( status.path()
                    , status.persistence()
                    , target
                    )
                  );
              }
            , [&] (artifact::state::LocalAndBacking const&) -> service::Result
              {
                return ResultFactory::make (status);
              }
            , [&] ( is_any_of
                    < artifact::state::LocalTemporary
                    , artifact::state::LocalDirty
                    , artifact::state::Released
                    , artifact::state::ExportFailed
                    , artifact::state::BackingOnly
                    > auto const&
                  ) -> service::Result
              {
                return ResultFactory::make
                  ( ErrorFactory::make<service::error::unavailable::Transition>
                    ( path
                    , status
                    , target
                    )
                  );
              }
            }
          );
      }

      auto fail_export
        ( service::result::Status const& status
        , artifact::Path const& path
        , std::string error
        )
        -> service::Result
      {
        using artifact::detail::StateFactory;
        using service::detail::ErrorFactory;
        using service::detail::ResultFactory;

        if (auto rejection {reject_if_temporary (status, path)})
        {
          return ResultFactory::make (std::move (*rejection));
        }

        auto const target
          { StateFactory::make
            ( artifact::state::ExportFailed {std::move (error)}
            )
          };

        return status.state().visit
          ( util::overloaded
            { [&] ( is_any_of
                    < artifact::state::Copying
                    , artifact::state::ExportFailed
                    > auto const&
                  ) -> service::Result
              {
                return ResultFactory::make
                  ( service::detail::ResultFactory::make_status
                    ( status.path()
                    , status.persistence()
                    , target
                    )
                  );
              }
            , [&] ( is_any_of
                    < artifact::state::LocalTemporary
                    , artifact::state::LocalDirty
                    , artifact::state::LocalAndBacking
                    , artifact::state::Released
                    , artifact::state::BackingOnly
                    > auto const&
                  ) -> service::Result
              {
                return ResultFactory::make
                  ( ErrorFactory::make<service::error::unavailable::Transition>
                    ( path
                    , status
                    , target
                    )
                  );
              }
            }
          );
      }

      auto imported
        ( artifact::Path const& path
        , std::optional<service::result::Status> const& existing
        ) -> service::Result
      {
        using artifact::detail::StateFactory;
        using service::detail::ErrorFactory;
        using service::detail::ResultFactory;

        auto const requested
          { service::detail::ResultFactory::make_status
            ( path
            , artifact::Persistence {artifact::persistence::Persistent{}}
            , StateFactory::make (artifact::state::LocalAndBacking{})
            )
          };

        if (!existing)
        {
          return ResultFactory::make (requested);
        }

        auto const& status {*existing};

        return status.state().visit
          ( util::overloaded
            { [&] ( is_any_of
                    < artifact::state::LocalTemporary
                    , artifact::state::LocalDirty
                    , artifact::state::Copying
                    , artifact::state::Released
                    , artifact::state::ExportFailed
                    > auto const&
                  ) -> service::Result
              {
                return service::detail::ResultFactory::make
                  ( ErrorFactory::make<service::error::conflict::Artifact>
                    ( path
                    , status
                    , requested
                    )
                  );
              }
            , [&] (artifact::state::LocalAndBacking const&) -> service::Result
              {
                return ResultFactory::make (status);
              }
            , [&] (artifact::state::BackingOnly const&) -> service::Result
              {
                return ResultFactory::make
                  ( service::detail::ResultFactory::make_status
                    ( path
                    , status.persistence()
                    , requested.state()
                    )
                  );
              }
            }
          );
      }

      auto evicted
        ( service::result::Status const& status
        , artifact::Path const& path
        ) -> Eviction
      {
        using artifact::detail::StateFactory;
        using service::detail::ErrorFactory;
        using service::detail::ResultFactory;

        return status.persistence().visit
          ( util::overloaded
            { [&] (artifact::persistence::Temporary const&) -> Eviction
              {
                auto const target
                  { StateFactory::make (artifact::state::Released{})
                  };

                return status.state().visit
                  ( util::overloaded
                    { [&] (artifact::state::LocalTemporary const&) -> Eviction
                      {
                        return Eviction
                          { .outcome = ResultFactory::make
                              ( service::detail::ResultFactory::make_status
                                ( status.path()
                                , status.persistence()
                                , target
                                )
                              )
                          , .remove_local = true
                          };
                      }
                    , [&] ( is_any_of
                            < artifact::state::LocalDirty
                            , artifact::state::Copying
                            , artifact::state::LocalAndBacking
                            , artifact::state::ExportFailed
                            , artifact::state::BackingOnly
                            > auto const&
                          ) -> Eviction
                      {
                        return Eviction
                          { .outcome = ResultFactory::make
                              ( ErrorFactory::make
                                < service::error::unavailable::Transition
                                >
                                ( path
                                , status
                                , target
                                )
                              )
                          , .remove_local = false
                          };
                      }
                    , [&] (artifact::state::Released const&) -> Eviction
                      {
                        return Eviction
                          { .outcome = ResultFactory::make (status)
                          , .remove_local = false
                          };
                      }
                    }
                  );
              }
            , [&] (artifact::persistence::Persistent const&) -> Eviction
              {
                return status.state().visit
                  ( util::overloaded
                    { [&] ( is_any_of
                            < artifact::state::LocalTemporary
                            , artifact::state::LocalDirty
                            , artifact::state::Copying
                            , artifact::state::Released
                            > auto const&
                          ) -> Eviction
                      {
                        return Eviction
                          { .outcome = ResultFactory::make
                              ( ErrorFactory::make
                                < service::error::unavailable::Backing
                                >
                                ( path
                                , status
                                )
                              )
                          , .remove_local = false
                          };
                      }
                    , [&] ( artifact::state::LocalAndBacking const&
                          ) -> Eviction
                      {
                        return Eviction
                          { .outcome = ResultFactory::make
                              ( service::detail::ResultFactory::make_status
                                ( status.path()
                                , status.persistence()
                                , StateFactory::make
                                  ( artifact::state::BackingOnly{}
                                  )
                                )
                              )
                          , .remove_local = true
                          };
                      }
                    , [&] (artifact::state::ExportFailed const&) -> Eviction
                      {
                        return Eviction
                          { .outcome = ResultFactory::make
                              ( ErrorFactory::make
                                < service::error::failed::Export
                                >
                                ( path
                                )
                              )
                          , .remove_local = false
                          };
                      }
                    , [&] (artifact::state::BackingOnly const&) -> Eviction
                      {
                        return Eviction
                          { .outcome = ResultFactory::make (status)
                          , .remove_local = false
                          };
                      }
                    }
                  );
              }
            }
          );
      }
    }

    auto result_from_exception
      ( std::exception_ptr exception
      , artifact::Path const& location
      ) -> service::Result
    {
      using service::detail::ErrorFactory;
      using service::detail::ResultFactory;

      try
      {
        std::rethrow_exception (exception);
      }
      catch (service::error::invalid::Validation const& error)
      {
        return ResultFactory::make (error);
      }
      catch (service::error::failed::io::Read const& error)
      {
        return ResultFactory::make (error);
      }
      catch (service::error::failed::io::Write const& error)
      {
        return ResultFactory::make (error);
      }
      catch (service::error::failed::io::Close const& error)
      {
        return ResultFactory::make (error);
      }
      catch (service::error::failed::io::Remove const& error)
      {
        return ResultFactory::make (error);
      }
      catch (service::error::failed::Unexpected const& error)
      {
        return ResultFactory::make (error);
      }
      catch (std::invalid_argument const& error)
      {
        return ResultFactory::make_error<service::error::invalid::Argument>
          ( location
          , error.what()
          );
      }
      catch (...)
      {
        return ResultFactory::make_error<service::error::failed::Unexpected>
          ( ErrorFactory::make<service::error::Diagnostic>
            ( exception
            )
          );
      }
    }

    [[nodiscard]] auto status_of
      ( service::Result const& result
      ) -> service::result::Status const*
    {
      return result.visit
        ( [] (auto const& value) noexcept -> service::result::Status const*
          {
            if constexpr ( std::same_as
                           < std::remove_cvref_t<decltype (value)>
                           , service::result::Status
                           >
                         )
            {
              return std::addressof (value);
            }
            else
            {
              return nullptr;
            }
          }
        );
    }

    [[nodiscard]] auto is_status (service::Result const& result) -> bool
    {
      return status_of (result) != nullptr;
    }

    [[nodiscard]] auto with_path
      ( service::result::Status const& status
      , artifact::Path const& path
      ) -> service::result::Status
    {
      return service::detail::ResultFactory::make_status
        ( path
        , status.persistence()
        , status.state()
        );
    }

    template<typename Error>
      [[nodiscard]] auto with_path
        ( Error const& error
        , artifact::Path const& path
        ) -> service::Result
    {
      using service::detail::ResultFactory;

      if constexpr (std::derived_from<Error, service::error::failed::IO>)
      {
        return ResultFactory::make_error<Error>
          ( path, error.location(), error.diagnostic()
          );
      }
      else if constexpr
        (std::same_as<Error, service::error::invalid::Validation>)
      {
        return ResultFactory::make_error<Error>
          ( path, error.location(), error.violation()
          );
      }
      else if constexpr
        (std::same_as<Error, service::error::invalid::Argument>)
      {
        return ResultFactory::make_error<Error> (path, error.reason());
      }
      else if constexpr
        (std::same_as<Error, service::error::conflict::Exists>)
      {
        return ResultFactory::make_error<Error> (path, error.location());
      }
      else if constexpr
        (std::same_as<Error, service::error::conflict::Artifact>)
      {
        return ResultFactory::make_error<Error>
          ( path
          , with_path (error.existing(), path)
          , with_path (error.requested(), path)
          );
      }
      else if constexpr
        (std::same_as<Error, service::error::unavailable::Persistence>)
      {
        return ResultFactory::make_error<Error>
          ( path, error.existing(), error.requested()
          );
      }
      else if constexpr
        (std::same_as<Error, service::error::unavailable::Transition>)
      {
        return ResultFactory::make_error<Error>
          ( path, with_path (error.existing(), path), error.requested()
          );
      }
      else if constexpr
        (std::same_as<Error, service::error::unavailable::Backing>)
      {
        return ResultFactory::make_error<Error>
          ( path, with_path (error.existing(), path)
          );
      }
      else if constexpr
        (std::same_as<Error, service::error::unavailable::Artifact>)
      {
        auto existing {std::optional<service::result::Status>{}};
        if (error.existing())
        {
          existing.emplace (with_path (*error.existing(), path));
        }
        return ResultFactory::make_error<Error> (path, std::move (existing));
      }
      else if constexpr (std::same_as<Error, service::error::failed::Export>)
      {
        return ResultFactory::make_error<Error> (path);
      }
      else
      {
        static_assert (!requires { error.path(); });
        return ResultFactory::make (error);
      }
    }

    [[nodiscard]] auto with_path
      ( service::Result const& outcome
      , artifact::Path const& path
      ) -> service::Result
    {
      return outcome.visit
        ( util::overloaded
          { [&] ( is_any_of
                  < service::result::Invalid
                  , service::result::Conflict
                  , service::result::Unavailable
                  , service::result::Failed
                  > auto const& failure
                ) -> service::Result
            {
              return failure.visit
                ( [&] (auto const& error)
                  {
                    return with_path (error, path);
                  }
                );
            }
          , [&] (auto const&) -> service::Result
            {
              return outcome;
            }
          }
        );
    }

    template<typename Operation>
      [[nodiscard]] auto operation_result
        ( artifact::Path const& location
        , Operation operation
        ) -> std::invoke_result_t<Operation>
    try
    {
      return std::invoke (operation);
    }
    catch (...)
    {
      return result_from_exception (std::current_exception(), location);
    }

    template<typename Error, typename Operation>
      auto artifact_io
        ( artifact::Path const& artifact
        , std::filesystem::path const& location
        , Operation operation
        ) -> std::invoke_result_t<Operation>
    try
    {
      return std::invoke (operation);
    }
    catch (util::syscall::Error const&)
    {
      throw service::detail::ErrorFactory::make<Error>
        ( artifact
        , location
        , service::detail::ErrorFactory::make<service::error::Diagnostic>
          ( std::current_exception()
          )
        );
    }
    catch (std::system_error const&)
    {
      throw service::detail::ErrorFactory::make<Error>
        ( artifact
        , location
        , service::detail::ErrorFactory::make<service::error::Diagnostic>
          ( std::current_exception()
          )
        );
    }

    template<typename Operation>
      auto filesystem_call
        ( std::filesystem::path const& path
        , Operation operation
        ) -> std::invoke_result_t<Operation>
    try
    {
      return std::invoke (operation);
    }
    catch (util::syscall::Error const& error)
    {
      try
      {
        std::rethrow_if_nested (error);
      }
      catch (std::system_error const& cause)
      {
        std::throw_with_nested
          ( std::filesystem::filesystem_error
            { error.what()
            , path
            , cause.code()
            }
          );
      }

      throw;
    }

    struct UniqueFileDescriptor
    {
      explicit UniqueFileDescriptor (int value) noexcept
        : _value {value}
      {}

      UniqueFileDescriptor (UniqueFileDescriptor const&) = delete;
      UniqueFileDescriptor (UniqueFileDescriptor&& other) noexcept
        : _value {std::exchange (other._value, -1)}
      {}
      auto operator= (UniqueFileDescriptor const&) -> UniqueFileDescriptor& = delete;
      auto operator= (UniqueFileDescriptor&& other) noexcept -> UniqueFileDescriptor&
      {
        close();

        _value = std::exchange (other._value, -1);

        return *this;
      }

      ~UniqueFileDescriptor() noexcept
      {
        close();
      }

      [[nodiscard]] auto value() const noexcept -> int
      {
        return _value;
      }

      [[nodiscard]] auto release() noexcept -> int
      {
        return std::exchange (_value, -1);
      }

    private:
      auto close() noexcept -> void
      {
        if (_value == -1)
        {
          return;
        }
        try
        {
          util::syscall::close (release());
        }
        catch (util::syscall::Error const&)
        {
          util::FMT::print_noexcept
            ( stderr
            , "closing artifact descriptor failed: {}\n"
            , std::current_exception()
            );
        }
      }

      int _value;
    };

    using service::error::invalid::validation::FileTypeMismatch;

    [[nodiscard]] auto file_type_mismatch
      ( artifact::Path const& path
      , std::filesystem::path const& location
      , FileTypeMismatch::Expected expected
      , unsigned int mode
      ) -> service::error::invalid::Validation
    {
      using service::detail::ErrorFactory;
      using service::error::invalid::validation::Violation;

      return ErrorFactory::make<service::error::invalid::Validation>
        ( path
        , location
        , ErrorFactory::make<Violation>
          (ErrorFactory::make<FileTypeMismatch> (expected, mode))
        );
    }

    struct RequireDirectoryAncestors{};

    struct Entry
    {
      UniqueFileDescriptor parent;
      std::filesystem::path name;
      std::filesystem::path location;
      artifact::Path path;
    };

    // Keep every traversal and operation relative to an opened
    // directory. Checking a pathname and then reopening it would
    // permit symlink races.
    //
    [[nodiscard]] auto parent_entry
      ( std::filesystem::path const& root
      , std::filesystem::path const& artifact
      , artifact::Path const& path
      , bool create
      , std::optional<RequireDirectoryAncestors> require_directories = {}
      ) -> std::optional<Entry>
    {
      auto const root_descriptor
        { util::syscall::open (root.c_str(), O_PATH | O_DIRECTORY | O_CLOEXEC)
        };
      auto parent {UniqueFileDescriptor {root_descriptor}};

      auto location {root};
      auto missing {false};

      std::ranges::for_each
        ( artifact.parent_path()
        , [&] (auto const& component)
          {
            if (missing)
            {
              return;
            }

            location /= component;

            if (create)
            {
              try
              {
                filesystem_call
                  ( location
                  , [&]
                    {
                      util::syscall::mkdirat
                        ( parent.value()
                        , component.c_str()
                        , 0777
                        );
                    }
                  );
              }
              catch (std::filesystem::filesystem_error const& error)
              {
                if (error.code() != std::errc::file_exists)
                {
                  throw;
                }
              }
            }

            try
            {
              parent = UniqueFileDescriptor
                { filesystem_call
                  ( location
                  , [&]
                    {
                      return util::syscall::openat
                        ( parent.value()
                        , component.c_str()
                        , O_PATH | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC
                        );
                    }
                  )
                };
            }
            catch (std::filesystem::filesystem_error const& error)
            {
              if ( !create
                 && error.code() == std::errc::no_such_file_or_directory
                 )
              {
                missing = true;

                return;
              }

              if (error.code() == std::errc::not_a_directory)
              {
                auto const status
                  { util::syscall::fstatat
                    ( parent.value()
                    , component.c_str()
                    , AT_SYMLINK_NOFOLLOW
                    )
                  };

                if ( auto rejection
                     { reject_if_symlink (status, path, location)
                     }
                   )
                {
                  throw std::move (*rejection);
                }

                if (!create)
                {
                  if (require_directories && !S_ISDIR (status.st_mode))
                  {
                    throw file_type_mismatch
                      ( path
                      , location
                      , FileTypeMismatch::Directory{}
                      , status.st_mode
                      );
                  }

                  missing = true;

                  return;
                }
              }

              throw;
            }
          }
        );

      if (missing)
      {
        return {};
      }

      return Entry
        { .parent = std::move (parent)
        , .name = artifact.filename()
        , .location = root / artifact
        , .path = path
        };
    }

    [[nodiscard]] auto stat_rejecting_symlinks
      ( Entry const& entry
      ) -> std::optional<struct stat>
    try
    {
      auto const status
        { filesystem_call
          ( entry.location
          , [&]
            {
              return util::syscall::fstatat
                ( entry.parent.value()
                , entry.name.c_str()
                , AT_SYMLINK_NOFOLLOW
                );
            }
          )
        };

      if ( auto rejection
           { reject_if_symlink (status, entry.path, entry.location)
           }
         )
      {
        throw std::move (*rejection);
      }

      return status;
    }
    catch (std::filesystem::filesystem_error const& error)
    {
      if (error.code() == std::errc::no_such_file_or_directory)
      {
        return {};
      }

      throw;
    }

    [[nodiscard]] auto stat_rejecting_symlinks
      ( std::filesystem::path const& root
      , std::filesystem::path const& artifact
      , artifact::Path const& path
      , std::optional<RequireDirectoryAncestors> require_directories = {}
      ) -> std::optional<struct stat>
    {
      if ( auto const entry
           {parent_entry (root, artifact, path, false, require_directories)}
         )
      {
        return stat_rejecting_symlinks (*entry);
      }

      return {};
    }

    [[nodiscard]] auto validate_named_regular_file
      ( std::optional<struct stat> const& status
      , artifact::Path const& path
      , std::filesystem::path const& location
      ) -> std::optional<service::error::invalid::Validation>
    {
      using service::detail::ErrorFactory;

      if (!status || !S_ISREG (status->st_mode))
      {
        return ErrorFactory::make<service::error::invalid::Validation>
          ( path
          , location
          , ErrorFactory::make<service::error::invalid::validation::Violation>
            ( ErrorFactory::make<service::error::invalid::validation::File>
              ( status
                ? std::optional<unsigned int> {status->st_mode}
                : std::nullopt
              )
            )
          );
      }

      if (status->st_nlink == 0UL)
      {
        return ErrorFactory::make<service::error::invalid::Validation>
          ( path
          , location
          , ErrorFactory::make<service::error::invalid::validation::Violation>
            ( ErrorFactory::make<service::error::invalid::validation::Links>
              ( status->st_nlink
              )
            )
          );
      }

      return {};
    }

    template<typename Operation>
      [[nodiscard]] auto apply_to_locations
        ( service::Paths const& paths
        , Operation operation
        ) -> service::Results
    {
      auto results {service::detail::ResultFactory::make_results()};

      std::ranges::for_each
        ( service::detail::BatchAccess::paths (paths)
        , [&] (auto const& location)
          {
            service::detail::ResultFactory::add
              ( results
              , location
              , operation_result
                ( location
                , [&]
                  {
                    return std::invoke (operation, location);
                  }
                )
              );
          }
        );

      return results;
    }

    constexpr auto ordinary_mode_bits {S_IRWXU | S_IRWXG | S_IRWXO};
    constexpr auto special_mode_bits {S_ISUID | S_ISGID | S_ISVTX};
    constexpr auto file_mode_bits {ordinary_mode_bits | special_mode_bits};

    auto copy_artifact
      ( UniqueFileDescriptor const& input
      , UniqueFileDescriptor const& output
      , artifact::Path const& artifact
      , std::filesystem::path const& source
      , std::filesystem::path const& destination
      , struct stat const& input_status
      , std::size_t buffer_size
      ) -> void
    {
      artifact_io<service::error::failed::io::Write>
        ( artifact
        , destination
        , [&]
          {
            util::syscall::ftruncate (output.value(), input_status.st_size);
          }
        );

      auto const permissions {input_status.st_mode & ordinary_mode_bits};
      auto const buffer {util::buffer::Bytes {buffer_size}};
      auto const bytes {buffer.data<std::byte>()};

      // \todo use copy_file_range and fall back to send_file, similar
      // to what util::Copy does
      while (true)
      {
        auto count {ssize_t {0}};

        try
        {
          count = util::syscall::read_retrying_on_interrupt
            ( input.value()
            , bytes.data()
            , bytes.size()
            );
        }
        catch (util::syscall::Error const&)
        {
          using service::detail::ErrorFactory;

          std::throw_with_nested
            ( ErrorFactory::make<service::error::failed::io::Read>
              ( artifact
              , source
              , ErrorFactory::make<service::error::Diagnostic>
                ( std::current_exception()
                )
              )
            );
        }

        if (count == 0)
        {
          break;
        }

        auto written {ssize_t {0}};

        while (written < count)
        {
          try
          {
            auto const result
              { util::syscall::write_retrying_on_interrupt
                ( output.value()
                , bytes.data() + written
                , static_cast<std::size_t> (count - written)
                )
              };

            if (result == 0)
            {
              using service::detail::ErrorFactory;

              throw ErrorFactory::make<service::error::failed::io::Write>
                ( artifact
                , destination
                , ErrorFactory::make<service::error::Diagnostic>
                  ( "write returned zero"
                  )
                );
            }

            written += result;
          }
          catch (util::syscall::Error const&)
          {
            using service::detail::ErrorFactory;

            std::throw_with_nested
              ( ErrorFactory::make<service::error::failed::io::Write>
                ( artifact
                , destination
                , ErrorFactory::make<service::error::Diagnostic>
                  ( std::current_exception()
                  )
                )
              );
          }
        }
      }

      artifact_io<service::error::failed::io::Write>
        ( artifact
        , destination
        , [&]
          {
            util::syscall::fchmod (output.value(), permissions);
            auto const status {util::syscall::fstat (output.value())};
            auto const actual {status.st_mode & file_mode_bits};

            if (actual != permissions)
            {
              using service::detail::ErrorFactory;

              throw ErrorFactory::make<service::error::failed::io::Write>
                ( artifact
                , destination
                , ErrorFactory::make<service::error::Diagnostic>
                  ( fmt::format
                    ( "unable to preserve permissions: requested {:04o}, "
                      "observed {:04o}"
                    , permissions
                    , actual
                    )
                  )
                );
            }
          }
        );
    }

    auto close_artifact
      ( UniqueFileDescriptor& file
      , artifact::Path const& artifact
      , std::filesystem::path const& location
      ) -> void
    try
    {
      util::syscall::close (file.release());
    }
    catch (util::syscall::Error const&)
    {
      using service::detail::ErrorFactory;

      std::throw_with_nested
        ( ErrorFactory::make<service::error::failed::io::Close>
          ( artifact
          , location
          , ErrorFactory::make<service::error::Diagnostic>
            ( std::current_exception()
            )
          )
        );
    }

    struct StagingName
    {
      StagingName (int parent, std::string const& name) noexcept
        : _parent {parent}
        , _name {name}
      {}

      StagingName (StagingName const&) = delete;
      StagingName (StagingName&&) = delete;
      auto operator= (StagingName const&) -> StagingName& = delete;
      auto operator= (StagingName&&) -> StagingName& = delete;

      ~StagingName() noexcept
      {
        try
        {
          remove();
        }
        catch (util::syscall::Error const&)
        {
          util::FMT::print_noexcept
            ( stderr
            , "removing staging file {} failed: {}\n"
            , _name
            , std::current_exception()
            );
        }
      }

      auto claim() noexcept -> void
      {
        _owned = true;
      }

      auto release() noexcept -> void
      {
        _owned = false;
      }

      auto remove() -> void
      {
        if (_owned)
        {
          util::syscall::unlinkat (_parent, _name.c_str(), 0);

          release();
        }
      }

    private:
      int _parent;
      std::string const& _name;
      bool _owned {false};
    };

    [[nodiscard]] auto random_identifier() -> std::string;

    [[nodiscard]] auto open_named_staging
      ( int parent
      , std::string const& name
      ) -> UniqueFileDescriptor
    {
      return UniqueFileDescriptor
        { util::syscall::openat
          ( parent
          , name.c_str()
          , O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC
          , 0000
          )
        };
    }

    [[nodiscard]] auto open_anonymous_staging
      ( int parent
      ) -> UniqueFileDescriptor
    {
      return UniqueFileDescriptor
        { util::syscall::openat
          ( parent
          , "."
          , O_TMPFILE | O_WRONLY | O_CLOEXEC
          , 0000
          )
        };
    }

    [[nodiscard]] auto descriptor_path (int descriptor) -> std::string
    {
      return fmt::format ("/proc/self/fd/{}", descriptor);
    }

    [[nodiscard]] auto unsupported_operation
      ( std::error_code code
      ) noexcept -> bool
    {
      return code == std::errc::operation_not_supported
          || code == std::errc::function_not_supported
        ;
    }

    template<typename Operation, typename Unsupported>
      [[nodiscard]] auto probe_operation
        ( Entry const& destination
        , Operation operation
        , Unsupported unsupported
        ) -> bool
    try
    {
      filesystem_call (destination.location, operation);

      return true;
    }
    catch (std::filesystem::filesystem_error const& error)
    {
      if (unsupported_operation (error.code()) || unsupported (error.code()))
      {
        return false;
      }

      throw;
    }

    [[nodiscard]] auto probe_publication
      ( Entry const& destination
      ) -> Publication
    {
      auto const parent {destination.parent.value()};
      auto const prefix {fmt::format (".mcs-probe-{}", random_identifier())};
      auto const source {prefix + "-source"};
      auto const target {prefix + "-target"};

      if (source == destination.name || target == destination.name)
      {
        throw std::runtime_error {"publication probe name conflicts"};
      }

      auto source_name {StagingName {parent, source}};
      auto target_name {StagingName {parent, target}};
      auto named {open_named_staging (parent, source)};

      source_name.claim();

      close_artifact
        ( named
        , destination.path
        , destination.location.parent_path() / source
        );

      if ( probe_operation
           ( destination
           , [&]
             {
               util::syscall::renameat2
                 ( parent
                 , source.c_str()
                 , parent
                 , target.c_str()
                 , RENAME_NOREPLACE
                 );
              }
           , [] (std::error_code code) noexcept
             {
               return code == std::errc::invalid_argument;
             }
           )
         )
      {
        source_name.release();
        target_name.claim();
        target_name.remove();

        return publication::Rename{};
      }

      auto anonymous {UniqueFileDescriptor {-1}};

      if ( probe_operation
           ( destination
           , [&]
             {
               anonymous = open_anonymous_staging (parent);
             }
           , [] (std::error_code code) noexcept
             {
               return code == std::errc::invalid_argument
                   || code == std::errc::is_a_directory
                 ;
             }
           )
         )
      {
        auto const descriptor {descriptor_path (anonymous.value())};

        auto const linked
          { probe_operation
            ( destination
            , [&]
              {
                util::syscall::linkat
                  ( AT_FDCWD
                  , descriptor.c_str()
                  , parent
                  , target.c_str()
                  , AT_SYMLINK_FOLLOW
                  );
              }
            , [&] (std::error_code code)
              {
                if (code != std::errc::no_such_file_or_directory)
                {
                  return false;
                }

                auto error {std::error_code{}};

                std::ignore = std::filesystem::status (descriptor, error);

                return error == std::errc::no_such_file_or_directory
                    || error == std::errc::not_a_directory
                  ;
              }
            )
          };

        if (linked)
        {
          target_name.claim();
          target_name.remove();
        }

        close_artifact (anonymous, destination.path, destination.location);

        if (linked)
        {
          source_name.remove();

          return publication::Anonymous{};
        }
      }

      auto const linked
        { probe_operation
          ( destination
          , [&]
            {
              util::syscall::linkat
                ( parent
                , source.c_str()
                , parent
                , target.c_str()
                , 0
                );
            }
          , [] (std::error_code) noexcept
            {
              return false;
            }
          )
        };

      if (linked)
      {
        target_name.claim();
      }

      source_name.remove();
      target_name.remove();

      if (linked)
      {
        return publication::NamedLink{};
      }

      return publication::Unsupported{};
    }

    [[nodiscard]] auto mount_id
      ( Entry const& destination
      ) -> std::optional<std::uint64_t>
    try
    {
      auto const status
        { filesystem_call
          ( destination.location
          , [&]
            {
              return util::syscall::statx
                ( destination.parent.value()
                , ""
                , AT_EMPTY_PATH
                , STATX_MNT_ID
                );
            }
          )
        };

      if ((status.stx_mask & STATX_MNT_ID) == 0)
      {
        return {};
      }

      return status.stx_mnt_id;
    }
    catch (std::filesystem::filesystem_error const& error)
    {
      auto const code {error.code()};

      if (  unsupported_operation (code)
         || code == std::errc::invalid_argument
         )
      {
        return {};
      }

      throw;
    }

    [[nodiscard]] auto publication_strategy
      ( Entry const& destination
      , PublicationCache& cache
      ) -> Publication
    {
      auto const parent {destination.parent.value()};
      auto const mount {mount_id (destination)};

      auto const lock {std::scoped_lock {cache.guard}};

      auto const discover
        { [&] (auto& strategies, auto key)
          {
            if ( auto const strategy {strategies.find (key)}
               ; strategy != strategies.end()
               )
            {
              return strategy->second;
            }

            return strategies.emplace
              ( key
              , probe_publication (destination)
              ).first->second
              ;
          }
        };
      return mount
        ? discover (cache.mounts, *mount)
        : discover (cache.devices, util::syscall::fstat (parent).st_dev)
        ;
    }

    [[nodiscard]] auto transfer_artifact
      ( std::filesystem::path const& source_root
      , std::filesystem::path const& destination_root
      , std::filesystem::path const& artifact
      , artifact::Path const& path
      , char const* staging_marker
      , std::size_t buffer_size
      , PublicationCache& publication_cache
      ) -> std::optional<service::Result>
    {
      auto const source
        { artifact_io<service::error::failed::io::Read>
          ( path
          , source_root / artifact
          , [&]
            {
              return parent_entry (source_root, artifact, path, false);
            }
          )
        };

      if (!source)
      {
        using service::detail::ErrorFactory;

        throw ErrorFactory::make<service::error::failed::io::Read>
          ( path
          , source_root / artifact
          , ErrorFactory::make<service::error::Diagnostic>
            ( "source parent directory is missing"
            )
          );
      }

      auto const input_descriptor
        { artifact_io<service::error::failed::io::Read>
          ( path
          , source->location
          , [&]
            {
              return util::syscall::openat
                ( source->parent.value()
                , source->name.c_str()
                , O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC
                );
            }
          )
        };

      auto const input {UniqueFileDescriptor {input_descriptor}};
      auto const input_status
        { artifact_io<service::error::failed::io::Read>
          ( path
          , source->location
          , [&]
            {
              return util::syscall::fstat (input.value());
            }
          )
        };

      if ( auto invalid
           { validate_named_regular_file
             ( input_status
             , path
             , source->location
             )
           }
         )
      {
        return service::detail::ResultFactory::make (std::move (*invalid));
      }

      if ((input_status.st_mode & special_mode_bits) != 0)
      {
        using service::detail::ErrorFactory;

        throw ErrorFactory::make<service::error::failed::io::Read>
          ( path
          , source->location
          , ErrorFactory::make<service::error::Diagnostic>
            ( fmt::format
              ( "setuid, setgid, and sticky mode bits are unsupported "
                "(mode {:04o})"
              , input_status.st_mode & file_mode_bits
              )
            )
          );
      }

      auto const destination
        { artifact_io<service::error::failed::io::Write>
          ( path
          , destination_root / artifact
          , [&]
            {
              return parent_entry (destination_root, artifact, path, true);
            }
          )
        };

      if (!destination)
      {
        throw std::logic_error {"destination parent directory is missing"};
      }

      if (stat_rejecting_symlinks (*destination))
      {
        using service::detail::ResultFactory;

        return ResultFactory::make_error<service::error::conflict::Exists>
          ( path
          , destination->location
          );
      }

      auto const strategy
        { artifact_io<service::error::failed::io::Write>
          ( path
          , destination->location
          , [&]
            {
              auto const selected
                { publication_strategy (*destination, publication_cache)
                };

              if (std::holds_alternative<publication::Unsupported> (selected))
              {
                throw std::system_error
                  { std::make_error_code (std::errc::operation_not_supported)
                  , "no supported no-replace publication method "
                    "(rename, anonymous file, or hard link)"
                  };
              }

              return selected;
            }
          )
        };

      auto const parent {destination->parent.value()};
      auto const anonymous
        { std::holds_alternative<publication::Anonymous> (strategy)
        };
      auto const rename
        { std::holds_alternative<publication::Rename> (strategy)
        };

      auto staging
        { fmt::format
          ( "{}{:x}-{:x}"
          , staging_marker
          , util::syscall::getpid()
          , std::hash<std::filesystem::path>{} (artifact)
          )
        };

      // Staging must never create the final entry before publication.
      if (staging == destination->name.native())
      {
        staging += '-';
      }

      auto const staging_location
        { anonymous
        ? destination->location
        : destination->location.parent_path() / staging
        };

      auto staging_name {StagingName {parent, staging}};

      auto output
        { artifact_io<service::error::failed::io::Write>
          ( path
          , staging_location
          , [&]
            {
              return anonymous
                ? open_anonymous_staging (parent)
                : open_named_staging (parent, staging)
                ;
            }
          )
        };

      if (!anonymous)
      {
        staging_name.claim();
      }

      copy_artifact
        ( input
        , output
        , path
        , source->location
        , staging_location
        , input_status
        , buffer_size
        );

      if (!anonymous)
      {
        close_artifact (output, path, staging_location);
      }

      auto const published
        { artifact_io<service::error::failed::io::Write>
          ( path
          , destination->location
          , [&]() -> bool
            {
              auto const final_name {destination->name.c_str()};

              try
              {
                filesystem_call
                  ( destination->location
                  , [&]
                    {
                      if (rename)
                      {
                        util::syscall::renameat2
                          ( parent
                          , staging.c_str()
                          , parent
                          , final_name
                          , RENAME_NOREPLACE
                          );

                        staging_name.release();
                      }
                      else if (anonymous)
                      {
                        auto const descriptor
                          { descriptor_path (output.value())
                          };

                        util::syscall::linkat
                          ( AT_FDCWD
                          , descriptor.c_str()
                          , parent
                          , final_name
                          , AT_SYMLINK_FOLLOW
                          );
                      }
                      else
                      {
                        util::syscall::linkat
                          ( parent
                          , staging.c_str()
                          , parent
                          , final_name
                          , 0
                          );
                      }
                    }
                  );

                return true;
              }
              catch (std::filesystem::filesystem_error const& error)
              {
                if (error.code() == std::errc::file_exists)
                {
                  return false;
                }

                throw;
              }
            }
          )
        };

      artifact_io<service::error::failed::io::Remove>
        ( path
        , staging_location
        , [&]
          {
            try
            {
              filesystem_call
                ( staging_location
                , [&]
                  {
                    staging_name.remove();
                  }
                );
            }
            catch (std::filesystem::filesystem_error const& error)
            {
              if (published)
              {
                std::throw_with_nested
                  ( std::filesystem::filesystem_error
                    { fmt::format ("published '{}'; staging cleanup failed",
                                   destination->location.native())
                    , staging_location
                    , error.code()
                    }
                  );
              }
              throw;
            }
          }
        );

      if (!published)
      {
        return service::detail::ResultFactory::make_error
          < service::error::conflict::Exists
          > (path, destination->location);
      }

      if (anonymous)
      {
        close_artifact (output, path, destination->location);
      }

      return {};
    }

    auto remove_artifact
      ( std::filesystem::path const& artifact
      , artifact::Path const& path
      , std::filesystem::path const& root
      , bool forget = false
      ) -> void
    try
    {
      auto const entry {parent_entry (root, artifact, path, false)};
      auto const status
        { entry ? stat_rejecting_symlinks (*entry) : std::nullopt
        };

      if (!entry || !status)
      {
        if (forget)
        {
          return;
        }

        using service::detail::ErrorFactory;

        throw ErrorFactory::make<service::error::failed::io::Remove>
          ( path
          , root / artifact
          , ErrorFactory::make<service::error::Diagnostic>
            ( "filesystem::remove returned false"
            )
          );
      }

      if (forget)
      {
        if ( auto invalid
             {validate_named_regular_file (status, path, entry->location)}
           )
        {
          throw std::move (*invalid);
        }
      }

      util::syscall::unlinkat
        ( entry->parent.value()
        , entry->name.c_str()
        , 0
        );
    }
    catch (std::filesystem::filesystem_error const& error)
    {
      using service::detail::ErrorFactory;

      throw ErrorFactory::make<service::error::failed::io::Remove>
        ( path
        , root / artifact
        , ErrorFactory::make<service::error::Diagnostic>
          ( std::current_exception()
          )
        );
    }
    catch (util::syscall::Error const&)
    {
      using service::detail::ErrorFactory;

      std::throw_with_nested
        ( ErrorFactory::make<service::error::failed::io::Remove>
          ( path
          , root / artifact
          , ErrorFactory::make<service::error::Diagnostic>
            ( std::current_exception()
            )
          )
        );
    }
  }

  namespace
  {
    [[nodiscard]] auto random_identifier() -> std::string
    {
      auto bytes {std::array<std::uint8_t, 16>{}};
      auto const count
        { util::syscall::getrandom (bytes.data(), bytes.size(), 0)
        };

      if (std::cmp_not_equal (count, bytes.size()))
      {
        throw std::runtime_error {"could not generate a random identifier"};
      }

      auto identifier {std::string{}};
      identifier.reserve (2 * bytes.size());

      std::ranges::for_each
        ( bytes
        , [&] (std::uint8_t byte)
          {
            fmt::format_to (std::back_inserter (identifier), "{:02x}", byte);
          }
        );

      return identifier;
    }
  }

  Service::Implementation::Implementation (Configuration configuration)
    : _configuration {std::move (configuration)}
    , _wait_instance {random_identifier()}
    , _export_queue {_configuration.tuning().export_queue, this}
    , _import_queue {_configuration.tuning().import_queue, this}
  {}

  Service::Implementation::WaitSignal::WaitSignal
    ( asio::any_io_executor executor
    )
      : _strand {asio::make_strand (std::move (executor))}
      , _timer {_strand}
  {}

  auto Service::Implementation::WaitSignal::get_executor
    (
    ) const noexcept -> asio::strand<asio::any_io_executor> const&
  {
    return _strand;
  }

  auto Service::Implementation::WaitSignal::expires_at
    ( std::chrono::steady_clock::time_point deadline
    ) -> void
  {
    _timer.expires_at (deadline);
  }

  auto Service::Implementation::WaitSignal::wait() -> asio::awaitable<void>
  {
    auto error {asio::error_code{}};

    co_await _timer.async_wait
      ( asio::redirect_error (asio::use_awaitable, error)
      );

    if (error && error != asio::error::operation_aborted)
    {
      throw std::system_error {error};
    }
  }

  auto Service::Implementation::snapshot
    ( ResolvedArtifact const& artifact
    ) const -> std::optional<service::result::Status>
  {
    auto const lock {std::scoped_lock {_metadata_guard}};

    if ( auto const position {_states.find (artifact.relative_path)}
       ; position != std::end (_states)
       )
    {
      return with_path (position->second, artifact.absolute_path);
    }

    return {};
  }

  auto Service::Implementation::is_abort_requested() const -> bool
  {
    auto const lock {std::scoped_lock {_metadata_guard}};

    return _abort_requested;
  }

  auto Service::Implementation::begin_operation() -> bool
  {
    auto const lock {std::scoped_lock {_metadata_guard}};

    if (_abort_requested)
    {
      return false;
    }

    ++_pending_operations;

    return true;
  }

  auto Service::Implementation::finish_operations
    ( std::size_t count
    ) noexcept -> void
  {
    auto const lock {std::scoped_lock {_metadata_guard}};

    _pending_operations -= count;
    _service_state_changed.notify_all();
  }

  auto Service::Implementation::commit
    ( ResolvedArtifact const& artifact
    , service::Result outcome
    ) -> service::Result
  {
    if (auto const next {status_of (outcome)})
    {
      auto const lock {std::scoped_lock {_metadata_guard}};

      auto const [position, inserted]
        { _states.try_emplace (artifact.relative_path, *next)
        };
      if (!inserted)
      {
        position->second = service::detail::ResultFactory::make_status
          ( position->second.path()
          , next->persistence()
          , next->state()
          );
      }
      _service_state_changed.notify_all();
    }

    return outcome;
  }

  auto Service::Implementation::record_export_result
    ( WorkItem const& item
    , service::Result outcome
    ) -> void
  {
    if (is_status (outcome))
    {
      _export_queue.clear_failure (item.relative_path());

      return;
    }

    _export_queue.set_failure (item.relative_path(), std::move (outcome));

    if ( auto const current {snapshot (item.resolved_artifact())}
       ; current && state::is<artifact::state::Copying> (current->state())
       )
    {
      auto failed
        { commit
          ( item.resolved_artifact()
          , state::fail_export
            ( *current
            , item.absolute_path()
            , "export failed"
            )
          )
        };

      if (!is_status (failed))
      {
        _export_queue.set_failure (item.relative_path(), std::move (failed));
      }
    }
  }

  auto Service::Implementation::resolve_artifact
    ( artifact::Path const& path
    ) const -> ResolvedArtifact
  {
    auto const mountpoint {_configuration.mountpoint().path()};
    auto const absolute {path.path()};
    if (std::ranges::any_of
        ( absolute
        , [] (auto const& component) noexcept
          {
            return component == "..";
          }
        )
       )
    {
      throw std::invalid_argument
        {"artifact path must not contain '..' components"};
    }

    auto const normalized_mountpoint {mountpoint.lexically_normal()};
    auto const normalized_absolute {absolute.lexically_normal()};
    auto const artifact
      { normalized_absolute.lexically_relative (normalized_mountpoint)
      };

    if (  artifact.empty()
       || artifact == "."
       || *std::begin (artifact) == ".."
       )
    {
      throw std::invalid_argument
        { "artifact location must be inside the mountpoint"
        };
    }

    if (artifact.native().find ('\0') != std::string::npos)
    {
      throw std::invalid_argument {"artifact path contains a null byte"};
    }

    auto const resolved
      { ResolvedArtifact
        { .absolute_path = path
        , .relative_path = artifact
        }
      };

    reject_symlinks_in_artifact_path (resolved);

    return resolved;
  }

  auto Service::Implementation::reject_symlinks_in_artifact_path
    ( ResolvedArtifact const& artifact
    ) const -> void
  {
    std::ignore = stat_rejecting_symlinks
      ( _configuration.mountpoint().path()
      , artifact.relative_path
      , artifact.absolute_path
      );

    std::ignore = stat_rejecting_symlinks
      ( _configuration.backing().path()
      , artifact.relative_path
      , artifact.absolute_path
      );
  }

  auto Service::Implementation::local_artifact_guard
    ( std::filesystem::path const& path
    ) -> std::mutex&
  {
    auto const lock {std::scoped_lock {_metadata_guard}};

    if ( auto const position {_local_artifact_guards.find (path)}
       ; position != std::end (_local_artifact_guards)
       )
    {
      return *position->second;
    }

    return *_local_artifact_guards.emplace
      ( path
      , std::make_unique<std::mutex>()
      ).first->second
      ;
  }

  auto Service::Implementation::produced_one
    ( artifact::Path const& path
    , artifact::Persistence persistence
    ) -> service::Result
  {
    using service::detail::ResultFactory;

    if (is_abort_requested())
    {
      return ResultFactory::make_error<service::error::unavailable::Aborted>();
    }

    auto resolved {resolve_artifact (path)};
    auto const& artifact {resolved.relative_path};

    auto outcome
      { std::invoke
        ( [&]() -> service::Result
          {
            auto const lock
              { std::scoped_lock {local_artifact_guard (artifact)}
              };

            if ( auto invalid
                 { validate_named_regular_file
                   ( stat_rejecting_symlinks
                     ( _configuration.mountpoint().path()
                     , artifact
                     , path
                     )
                   , path
                   , _configuration.mountpoint().path() / artifact
                   )
                 }
               )
            {
              return service::detail::ResultFactory::make
                ( std::move (*invalid)
                );
            }

            if ( stat_rejecting_symlinks
                 (_configuration.backing().path(), artifact, path)
               )
            {
              return ResultFactory::make_error<service::error::conflict::Exists>
                ( path
                , _configuration.backing().path() / artifact
                );
            }

            return commit
              ( resolved
              , state::produced (path, persistence, snapshot (resolved))
              );
          }
        )
      };

    if (auto const status {status_of (outcome)})
    {
      if (  persistence::is<artifact::persistence::Persistent> (persistence)
         && state::is<artifact::state::LocalDirty> (status->state())
         )
      {
        if ( auto aborted
             { _export_queue.enqueue (WorkItem {std::move (resolved)})
             }
           )
        {
          return ResultFactory::make (std::move (*aborted));
        }
      }
    }

    return outcome;
  }

  auto Service::Implementation::retry_produced_one
    ( artifact::Path const& path
    , artifact::Persistence persistence
    ) -> service::Result
  {
    using artifact::detail::StateFactory;
    using service::detail::ResultFactory;

    auto const resolved {resolve_artifact (path)};
    return _export_queue.enqueue_retry
      ( WorkItem {resolved}
      , [&] (auto&& schedule) -> service::Result
        {
          auto const current {snapshot (resolved)};
          if (!current)
          {
            return ResultFactory::make_error
              < service::error::unavailable::Artifact
              > (path, std::nullopt);
          }
          if (!same_persistence (current->persistence(), persistence))
          {
            return ResultFactory::make_error
              < service::error::unavailable::Persistence
              > (path, current->persistence(), persistence);
          }
          if (auto rejected {state::reject_if_temporary (*current, path)})
          {
            return ResultFactory::make (std::move (*rejected));
          }

          if (state::is<artifact::state::Released> (current->state()))
          {
            return ResultFactory::make_error
              < service::error::unavailable::Artifact
              > (path, current);
          }

          if ( !state::is<artifact::state::ExportFailed> (current->state())
            && !state::is<artifact::state::LocalDirty> (current->state())
             )
          {
            return ResultFactory::make (*current);
          }
          if ( auto invalid
               { validate_named_regular_file
                 ( stat_rejecting_symlinks
                   ( _configuration.mountpoint().path()
                   , resolved.relative_path
                   , path
                   )
                 , path
                 , _configuration.mountpoint().path() / resolved.relative_path
                 )
               }
             )
          {
            return ResultFactory::make (std::move (*invalid));
          }
          auto const destination
            {_configuration.backing().path() / resolved.relative_path};
          if ( stat_rejecting_symlinks
               ( _configuration.backing().path()
               , resolved.relative_path
               , path
               )
             )
          {
            return ResultFactory::make_error
              < service::error::conflict::Exists
              > (path, destination);
          }
          return std::invoke
            ( schedule
            , ResultFactory::make
              ( service::detail::ResultFactory::make_status
                ( path
                , persistence
                , StateFactory::make (artifact::state::LocalDirty{})
                )
              )
            );
        }
      );
  }

  auto Service::Implementation::evict_one
    ( artifact::Path const& path
    ) -> service::Result
  {
    using service::detail::ResultFactory;

    if (is_abort_requested())
    {
      return ResultFactory::make_error<service::error::unavailable::Aborted>();
    }

    auto const resolved {resolve_artifact (path)};

    auto const& artifact {resolved.relative_path};

    auto const initial {snapshot (resolved)};
    if (!initial)
    {
      return service::detail::ResultFactory::make_unknown();
    }

    if ( persistence::is<artifact::persistence::Persistent>
         ( initial->persistence()
         )
       )
    {
      auto lock {std::unique_lock {_metadata_guard}};

      _service_state_changed.wait
        ( lock
        , [&]
          {
            auto const current {_states.find (resolved.relative_path)};

            return _abort_requested
              || current == std::end (_states)
              || current->second.state().visit
                 ( util::overloaded
                   { [] ( is_any_of
                          < artifact::state::LocalDirty
                          , artifact::state::Copying
                          > auto const&
                        ) noexcept
                     {
                       return false;
                     }
                   , [] ( is_any_of
                          < artifact::state::LocalTemporary
                          , artifact::state::LocalAndBacking
                          , artifact::state::Released
                          , artifact::state::ExportFailed
                          , artifact::state::BackingOnly
                          > auto const&
                        ) noexcept
                     {
                       return true;
                     }
                   }
                 );
          }
        );

      if (_abort_requested)
      {
        return ResultFactory::make_error
          < service::error::unavailable::Aborted
          >();
      }
    }

    auto const lock {std::scoped_lock {local_artifact_guard (artifact)}};

    auto const current {snapshot (resolved)};
    if (!current)
    {
      return service::detail::ResultFactory::make_unknown();
    }

    auto plan {state::evicted (*current, path)};

    if (!is_status (plan.outcome))
    {
      return plan.outcome.visit
        ( util::overloaded
          { [&] (service::result::Failed const&) -> service::Result
            {
              if (auto recorded {_export_queue.take_failure (artifact)})
              {
                return with_path (*recorded, path);
              }

              return plan.outcome;
            }
          , [&] (auto const&) -> service::Result
            {
              return plan.outcome;
            }
          }
        );
    }

    if (plan.remove_local)
    {
      if ( persistence::is<artifact::persistence::Persistent>
           ( current->persistence()
           )
         )
      {
        if ( auto invalid
             { validate_named_regular_file
               ( stat_rejecting_symlinks
                 ( _configuration.backing().path()
                 , artifact
                 , path
                 )
               , path
               , _configuration.backing().path() / artifact
               )
             }
           )
        {
          return ResultFactory::make (std::move (*invalid));
        }
      }

      remove_artifact (artifact, path, _configuration.mountpoint().path());
    }

    return commit (resolved, std::move (plan.outcome));
  }

  auto Service::Implementation::forget_one
    ( artifact::Path const& path
    ) -> service::Result
  {
    using artifact::detail::StateFactory;
    using service::detail::ResultFactory;

    if (!begin_operation())
    {
      return ResultFactory::make_error
        < service::error::unavailable::Aborted
        >();
    }
    auto const completed
      { nonstd::make_scope_exit
        ( [&]() noexcept
          {
            finish_operations (1UL);
          }
        )
      };

    auto const resolved {resolve_artifact (path)};
    auto const& relative {resolved.relative_path};
    auto const lock {std::scoped_lock {local_artifact_guard (relative)}};
    auto const current {snapshot (resolved)};
    if (!current)
    {
      return ResultFactory::make_unknown();
    }

    auto const& previous {current->state()};
    if (state::is<artifact::state::Released> (previous))
    {
      return ResultFactory::make (*current);
    }

    auto const transition
      { [&] (auto next)
        {
          return commit
            ( resolved
            , ResultFactory::make
              ( service::detail::ResultFactory::make_status
                ( path, current->persistence(), StateFactory::make (next)
                )
              )
            );
        }
      };

    // A failed or queued export does not establish ownership of a
    // file at the destination. A failed import likewise leaves any
    // conflicting local file outside the catalog.
    //
    auto const both {state::is<artifact::state::LocalAndBacking> (previous)};
    auto const backing_only
      { state::is<artifact::state::BackingOnly> (previous)
      };

    if (!backing_only)
    {
      remove_artifact
        ( relative, path, _configuration.mountpoint().path(), true
        );

      if (both)
      {
        std::ignore = transition (artifact::state::BackingOnly{});
      }
    }

    if (both || backing_only)
    {
      remove_artifact (relative, path, _configuration.backing().path(), true);
    }

    _export_queue.clear_failure (relative);
    _import_queue.clear_failure (relative);

    return transition (artifact::state::Released{});
  }

  auto Service::Implementation::try_wait_one
    ( artifact::Path const& path
    , artifact::Persistence persistence
    , std::optional<ResolvedArtifact>& cached_artifact
    , PendingWait const& wait
    ) -> std::optional<service::Result>
  {
    using service::detail::ResultFactory;

    if (is_abort_requested())
    {
      return ResultFactory::make_error<service::error::unavailable::Aborted>();
    }

    if (!cached_artifact)
    {
      cached_artifact.emplace (resolve_artifact (path));
    }
    else
    {
      reject_symlinks_in_artifact_path (*cached_artifact);
    }

    auto const& resolved {*cached_artifact};
    auto const& artifact {resolved.relative_path};

    if (auto const local {snapshot (resolved)})
    {
      if (!same_persistence (local->persistence(), persistence))
      {
        return ResultFactory::make_error
          < service::error::unavailable::Persistence
          > ( path
            , local->persistence()
            , persistence
            );
      }

      using WaitResult = std::optional<service::Result>;

      if ( auto outcome
           { local->state().visit
             ( util::overloaded
               { [&] ( is_any_of
                       < artifact::state::LocalTemporary
                       , artifact::state::LocalDirty
                       , artifact::state::Copying
                       , artifact::state::LocalAndBacking
                       > auto const&
                     ) -> WaitResult
                 {
                   return ResultFactory::make (*local);
                 }
               , [&] (artifact::state::Released const&) -> WaitResult
                 {
                   return ResultFactory::make_error
                     < service::error::unavailable::Artifact
                     > ( path
                       , local
                       );
                 }
               , [&] (artifact::state::ExportFailed const&) -> WaitResult
                 {
                   if (auto failure {_export_queue.take_failure (artifact)})
                   {
                     return with_path (*failure, path);
                   }

                   return ResultFactory::make_error
                     < service::error::unavailable::Artifact
                     > ( path
                       , local
                       );
                 }
               , [] ( artifact::state::BackingOnly const&
                    ) noexcept -> WaitResult
                 {
                   return {};
                 }
               }
             )
           }
         )
      {
        return outcome;
      }
    }

    if (persistence::is<artifact::persistence::Temporary> (persistence))
    {
      return ResultFactory::make_error<service::error::unavailable::Artifact>
        ( path
        , std::nullopt
        );
    }

    auto const backing
      { stat_rejecting_symlinks
        ( _configuration.backing().path()
        , artifact
        , path
        , RequireDirectoryAncestors{}
        )
      };

    if (!backing)
    {
      return {};
    }

    if (!S_ISREG (backing->st_mode))
    {
      return ResultFactory::make
        ( file_type_mismatch
          ( path
          , _configuration.backing().path() / artifact
          , FileTypeMismatch::RegularFile{}
          , backing->st_mode
          )
        );
    }

    // Admission and cancellation must agree on which happened first.
    auto const lock {std::scoped_lock {_waiters_guard}};
    if (wait.cancelled)
    {
      return {};
    }

    if (auto failure {_import_queue.take_failure (artifact)})
    {
      return with_path (*failure, path);
    }

    if (auto aborted {_import_queue.try_enqueue (WorkItem {resolved})})
    {
      return ResultFactory::make (std::move (*aborted));
    }

    return {};
  }

  auto Service::Implementation::produced
    ( service::Artifacts const& artifacts
    , bool retry
    ) -> service::Results
  {
    using service::detail::ResultFactory;

    auto const rejection
      { std::invoke
        ( [&]() -> std::optional<service::Result>
          {
            auto const lock {std::scoped_lock {_metadata_guard}};

            if (_abort_requested)
            {
              return ResultFactory::make_error
                < service::error::unavailable::Aborted
                >();
            }

            if (_production_admission_closed && !retry)
            {
              return ResultFactory::make_error
                < service::error::unavailable::Closed
                >();
            }

            ++_active_productions;

            return {};
          }
        )
      };

    auto const completed
      { nonstd::make_scope_exit
        ( [&]() noexcept
          {
            if (!rejection)
            {
              auto const lock {std::scoped_lock {_metadata_guard}};
              --_active_productions;
              _service_state_changed.notify_all();
            }
          }
        )
      };

    auto results {service::detail::ResultFactory::make_results()};

    std::ranges::for_each
      ( service::detail::BatchAccess::artifacts (artifacts)
      , [&] (auto const& value)
        {
          auto const& path {value.first};

          service::detail::ResultFactory::add
            ( results
            , path
            , operation_result
              ( path
              , [&]
                {
                  return rejection
                    ? *rejection
                    : retry
                      ? retry_produced_one (path, value.second)
                      : produced_one (path, value.second)
                    ;
                }
              )
            );
        }
      );

    notify_waiters();

    return results;
  }

  auto Service::Implementation::evict
    ( service::Paths const& paths
    ) -> service::Results
  {
    auto results
      { apply_to_locations
        ( paths
        , [&] (auto const& location)
          {
            return evict_one (location);
          }
        )
      };

    notify_waiters();

    return results;
  }

  auto Service::Implementation::forget
    ( service::Paths const& paths
    ) -> service::Results
  {
    auto results
      { apply_to_locations
        ( paths
        , [&] (auto const& location)
          {
            return forget_one (location);
          }
        )
      };

    notify_waiters();

    return results;
  }

  auto Service::Implementation::wait
    ( service::Artifacts artifacts
    , service::wait::CorrelationID correlation_id
    , std::chrono::milliseconds timeout
    ) -> asio::awaitable<service::Results>
  {
    auto executor {co_await asio::this_coro::executor};

    auto signal {std::make_shared<WaitSignal> (std::move (executor))};

    co_return co_await asio::co_spawn
      ( signal->get_executor()
      , wait_on_signal
        ( std::move (artifacts), std::move (correlation_id), signal, timeout
        )
      , asio::use_awaitable
      );
  }

  auto Service::Implementation::wait_on_signal
    ( service::Artifacts artifacts
    , service::wait::CorrelationID correlation_id
    , std::shared_ptr<WaitSignal> signal
    , std::chrono::milliseconds timeout
    ) -> asio::awaitable<service::Results>
  {
    using service::detail::ResultFactory;

    struct PendingArtifact
    {
      artifact::Path path;
      artifact::Persistence persistence;
      std::optional<ResolvedArtifact> resolved;
    };

    auto const& requested
      { service::detail::BatchAccess::artifacts (artifacts)
      };
    auto pending {std::vector<PendingArtifact>{}};
    pending.reserve (requested.size());

    std::ranges::for_each
      ( requested
      , [&] (auto const& value)
        {
          pending.emplace_back
            ( PendingArtifact
              { .path = value.first
              , .persistence = value.second
              , .resolved = std::nullopt
              }
            );
        }
      );

    auto results {ResultFactory::make_results()};

    using TimePoint = std::chrono::steady_clock::time_point;

    auto const started {std::chrono::steady_clock::now()};
    auto const deadline
      { timeout == std::chrono::milliseconds::max()
      ? std::optional<TimePoint> {TimePoint::max()}
      : util::detail::try_make_steady_clock_deadline (timeout)
      };

    if (!deadline)
    {
      throw std::invalid_argument
        { "wait timeout must be non-negative and fit the steady clock"
        };
    }

    if (pending.empty())
    {
      co_return results;
    }

    auto wait
      { PendingWait
        { .signal = signal
        , .correlation_id = std::move (correlation_id)
        , .started = started
        , .timeout = timeout
        , .requested_count = requested.size()
        , .pending = requested
        }
      };
    auto const id
      { [&]
        {
          auto const lock {std::scoped_lock {_waiters_guard}};
          if (_next_wait == std::numeric_limits<std::uint64_t>::max())
          {
            throw std::overflow_error {"wait ID space exhausted"};
          }
          auto value
            {fmt::format ("{}:{:016x}", _wait_instance, _next_wait++)};
          _waiters.emplace (value, &wait);
          return value;
        }()
      };
    auto const unregister
      { nonstd::make_scope_exit
        ( [&]() noexcept
          {
            auto const lock {std::scoped_lock {_waiters_guard}};

            _waiters.erase (id);
          }
        )
      };

    while (!pending.empty())
    {
      // Other nodes publish backing files without notifying this
      // service.
      //
      auto const check_time {std::chrono::steady_clock::now()};

      auto const interval
        { _configuration.tuning().backing_poll_interval.value()
        };

      auto const remaining
        { std::chrono::duration_cast<std::chrono::milliseconds>
            (*deadline - check_time)
        };

      signal->expires_at ( interval <= remaining
                         ? check_time + interval
                         : *deadline
                         );

      std::erase_if
        ( pending
        , [&] (auto& value)
          {
            auto const& path {value.path};

            {
              auto const lock {std::scoped_lock {_waiters_guard}};
              if (wait.cancelled)
              {
                return false;
              }
            }

            if ( auto outcome
                 { operation_result
                   ( path
                   , [&]
                     {
                       return try_wait_one
                         ( path
                         , value.persistence
                         , value.resolved
                         , wait
                         );
                     }
                   )
                 }
               )
            {
              auto const lock {std::scoped_lock {_waiters_guard}};
              if (wait.cancelled)
              {
                return false;
              }
              ResultFactory::add (results, path, std::move (*outcome));
              wait.pending.erase (path);
              if (wait.pending.empty())
              {
                _waiters.erase (id);
              }

              return true;
            }

            return false;
          }
        );

      if (pending.empty())
      {
        break;
      }

      auto const finish
        { [&]
          {
            auto const lock {std::scoped_lock {_waiters_guard}};
            if ( wait.cancelled
              || std::chrono::steady_clock::now() >= *deadline
               )
            {
              _waiters.erase (id);
              return true;
            }
            return false;
          }()
        };

      if (finish)
      {
        std::ranges::for_each
          ( pending
          , [&] (auto const& value)
            {
              ResultFactory::add
                ( results
                , value.path
                , wait.cancelled
                  ? ResultFactory::make_error
                    <service::error::unavailable::Cancelled>()
                  : ResultFactory::make_timed_out()
                );
            }
          );

        break;
      }

      co_await signal->wait();
    }

    co_return results;
  }

  auto Service::Implementation::notify_waiters() -> void
  {
    // Unregistration must wait for posting, not just for the registry
    // snapshot. A completed wait may immediately destroy its
    // io_context.
    //
    auto const lock {std::scoped_lock {_waiters_guard}};

    std::ranges::for_each
      ( _waiters
      , [] (auto const& entry)
        {
          notify_waiter (entry.second->signal);
        }
      );
  }

  auto Service::Implementation::notify_waiter
    ( std::shared_ptr<WaitSignal> const& signal
    ) -> void
  {
    asio::post
      ( signal->get_executor()
      , [signal]
        {
          signal->expires_at (std::chrono::steady_clock::now());
        }
      );
  }

  auto Service::Implementation::list_wait
    (
    ) const -> std::vector<service::wait::Status>
  {
    using std::chrono::milliseconds;

    auto const lock {std::scoped_lock {_waiters_guard}};
    auto const now {std::chrono::steady_clock::now()};
    auto result {std::vector<service::wait::Status>{}};
    result.reserve (_waiters.size());

    std::ranges::for_each
      ( _waiters
      , [&] (auto const& entry)
        {
          auto const& wait {*entry.second};
          result.emplace_back
            ( service::wait::ID {entry.first}
            , wait.correlation_id
            , std::chrono::duration_cast<milliseconds> (now - wait.started)
            , wait.timeout == milliseconds::max()
              ? std::nullopt
              : std::optional<milliseconds> {wait.timeout}
            , wait.requested_count
            , wait.pending
            );
        }
      );
    return result;
  }

  auto Service::Implementation::cancel
    ( service::wait::ID const& id
    ) -> service::wait::CancellationResult
  {
    auto const lock {std::scoped_lock {_waiters_guard}};
    auto const entry {_waiters.find (id.value())};
    if (entry == _waiters.end())
    {
      return service::wait::NotPending{};
    }

    auto& wait {*entry->second};
    if (wait.cancelled)
    {
      return service::wait::AlreadyRequested{};
    }

    notify_waiter (wait.signal);
    wait.cancelled = true;

    return service::wait::Requested{};
  }

  auto Service::Implementation::status
    ( service::Paths const& paths
    ) const -> service::Results
  {
    using service::detail::ResultFactory;

    return apply_to_locations
      ( paths
      , [&] (artifact::Path const& path) -> service::Result
        {
          auto const resolved {resolve_artifact (path)};

          if (auto current {snapshot (resolved)})
          {
            return ResultFactory::make (std::move (*current));
          }

          return ResultFactory::make_unknown();
        }
      );
  }

  auto Service::Implementation::list() const -> service::Results
  {
    using service::detail::ResultFactory;

    auto statuses {std::vector<service::result::Status>{}};
    {
      auto const lock {std::scoped_lock {_metadata_guard}};

      statuses.reserve (_states.size());

      std::ranges::copy
        ( _states | std::views::values
        , std::back_inserter (statuses)
        );
    }

    auto results {ResultFactory::make_results()};

    std::ranges::for_each
      ( statuses
      , [&] (auto& status)
        {
          auto path {status.path()};
          ResultFactory::add
            ( results
            , std::move (path)
            , ResultFactory::make (std::move (status))
            );
        }
      );

    return results;
  }

  template<typename Operation, typename Record>
    auto Service::Implementation::process_transfer
      ( WorkItem const& item
      , Operation&& operation
      , Record&& record
      ) -> void
  try
  {
    auto const lock
      { std::scoped_lock {local_artifact_guard (item.relative_path())}
      };

    std::invoke
      ( std::forward<Record> (record)
      , operation_result
          ( item.absolute_path()
          , std::forward<Operation> (operation)
          )
      );
  }
  catch (...)
  {
    std::invoke
      ( std::forward<Record> (record)
      , result_from_exception
          ( std::current_exception()
          , item.absolute_path()
          )
      );
  }

  auto Service::Implementation::process_export
    ( WorkItem const& item
    ) -> void
  {
    process_transfer
      ( item
      , [&]() -> service::Result
        {
          auto const current {snapshot (item.resolved_artifact())};

          if (!current)
          {
            return service::detail::ResultFactory::make_unknown();
          }

          if (state::is<artifact::state::Released> (current->state()))
          {
            return service::detail::ResultFactory::make (*current);
          }

          auto started
            { commit
              ( item.resolved_artifact()
              , state::start_export (*current, item.absolute_path())
              )
            };

          auto const copying {status_of (started)};

          if (  !copying
             || state::is<artifact::state::LocalAndBacking> (copying->state())
             )
          {
            return started;
          }

          if ( auto failure
               { transfer_artifact
                 ( _configuration.mountpoint().path()
                 , _configuration.backing().path()
                 , item.relative_path()
                 , item.absolute_path()
                 , ".mcs-staging-"
                 , _configuration.tuning().transfer_buffer_size.value()
                 , _publication
                 )
               }
             )
          {
            return std::move (*failure);
          }

          return commit
            ( item.resolved_artifact()
            , state::complete_export (*copying, item.absolute_path())
            );
        }
      , [&] (service::Result outcome)
        {
          record_export_result (item, std::move (outcome));
        }
      );

    notify_waiters();
  }

  auto Service::Implementation::process_import
    ( WorkItem const& item
    ) -> void
  {
    process_transfer
      ( item
      , [&]() -> service::Result
        {
          auto const current {snapshot (item.resolved_artifact())};

          if (  current
             && state::is<artifact::state::Released> (current->state())
             )
          {
            return service::detail::ResultFactory::make (*current);
          }

          auto imported {state::imported (item.absolute_path(), current)};

          if (  !is_status (imported)
             || (  current
                && state::is<artifact::state::LocalAndBacking>
                   ( current->state()
                   )
                )
             )
          {
            return imported;
          }

          if ( auto failure
               { transfer_artifact
                 ( _configuration.backing().path()
                 , _configuration.mountpoint().path()
                 , item.relative_path()
                 , item.absolute_path()
                 , ".mcs-import-"
                 , _configuration.tuning().transfer_buffer_size.value()
                 , _publication
                 )
               }
             )
          {
            return std::move (*failure);
          }

          return commit (item.resolved_artifact(), std::move (imported));
        }
      , [&] (service::Result outcome)
        {
          if (is_status (outcome))
          {
            _import_queue.clear_failure (item.relative_path());
          }
          else
          {
            _import_queue.set_failure
              ( item.relative_path()
              , std::move (outcome)
              );
          }
        }
      );

    notify_waiters();
  }

  auto Service::Implementation::finalize() -> void
  {
    using service::detail::ErrorFactory;

    auto const statuses
      { std::invoke
        ( [&]
          {
            auto lock {std::unique_lock {_metadata_guard}};

            _production_admission_closed = true;

            _service_state_changed.wait
              ( lock
              , [&]() noexcept
                {
                  return _abort_requested
                    || (  _active_productions == 0UL
                       && _pending_operations == 0UL
                       )
                    ;
                }
              );

            if (_abort_requested)
            {
              throw ErrorFactory::make<service::error::unavailable::Aborted>();
            }

            return _states;
          }
        )
      };

    auto unbacked {std::vector<artifact::Path>{}};

    std::ranges::for_each
      ( statuses
      , [&] (auto const& value)
        {
          auto const& status {value.second};

          if ( status.state().visit
               ( util::overloaded
                 { [] ( is_any_of
                        < artifact::state::LocalDirty
                        , artifact::state::Copying
                        , artifact::state::ExportFailed
                        > auto const&
                      ) noexcept
                   {
                     return true;
                   }
                 , [] ( is_any_of
                        < artifact::state::LocalTemporary
                        , artifact::state::LocalAndBacking
                        , artifact::state::Released
                        , artifact::state::BackingOnly
                        > auto const&
                      ) noexcept
                   {
                     return false;
                   }
                 }
               )
             )
          {
            unbacked.emplace_back (status.path());
          }
        }
      );

    if (!unbacked.empty())
    {
      std::ranges::sort (unbacked);

      throw ErrorFactory::make<service::error::failed::Unbacked>
        ( std::move (unbacked)
        );
    }
  }

  auto Service::Implementation::abort() noexcept -> void
  {
    {
      auto lock {std::unique_lock {_metadata_guard}};

      if (_abort_requested)
      {
        _service_state_changed.wait
          ( lock
          , [&]() noexcept
            {
              return _abort_completed;
            }
          );

        return;
      }

      _abort_requested = true;

      _service_state_changed.notify_all();
    }

    try
    {
      notify_waiters();
    }
    catch (...)
    {
      util::FMT::print_noexcept
        ( stderr
        , "notifying artifact waiters during abort failed: {}\n"
        , std::current_exception()
        );
    }

    auto const dropped
      { _export_queue.request_abort() + _import_queue.request_abort()
      };

    finish_operations (dropped);

    _export_queue.stop_workers();
    _import_queue.stop_workers();

    {
      auto lock {std::unique_lock {_metadata_guard}};

      _service_state_changed.wait
        ( lock
        , [&]() noexcept
          {
            return _active_productions == 0UL && _pending_operations == 0UL;
          }
        );

      _abort_completed = true;
      _service_state_changed.notify_all();
    }
  }

  Service::Implementation::~Implementation() noexcept
  {
    abort();
  }

  Service::Service (Configuration configuration)
    : _implementation
      { std::make_unique<Implementation> (std::move (configuration))
      }
  {}

  Service::~Service() noexcept = default;

  auto Service::produced
    ( service::Artifacts const& artifacts
    , bool retry
    ) -> service::Results
  {
    return _implementation->produced (artifacts, retry);
  }

  auto Service::evict (service::Paths const& paths) -> service::Results
  {
    return _implementation->evict (paths);
  }

  auto Service::forget (service::Paths const& paths) -> service::Results
  {
    return _implementation->forget (paths);
  }

  auto Service::wait
    ( service::Artifacts const& artifacts
    , service::wait::CorrelationID correlation_id
    , std::chrono::milliseconds timeout
    ) -> asio::awaitable<service::Results>
  {
    return _implementation->wait
      ( artifacts, std::move (correlation_id), timeout
      );
  }

  auto Service::list_wait() const -> std::vector<service::wait::Status>
  {
    return _implementation->list_wait();
  }

  auto Service::cancel
    ( service::wait::ID const& id
    ) -> service::wait::CancellationResult
  {
    return _implementation->cancel (id);
  }

  auto Service::status (service::Paths const& paths) const -> service::Results
  {
    return _implementation->status (paths);
  }

  auto Service::list() const -> service::Results
  {
    return _implementation->list();
  }

  auto Service::finalize() -> void
  {
    _implementation->finalize();
  }

  auto Service::abort() noexcept -> void
  {
    _implementation->abort();
  }
}
