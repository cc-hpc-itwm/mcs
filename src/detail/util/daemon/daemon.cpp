// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <exception>
#include <fcntl.h>
#include <fmt/format.h>
#include <limits>
#include <mcs/nonstd/scope/exit.hpp>
#include <mcs/serialization/OArchive.hpp>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/load_from.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/util/FMT/STD/exception.hpp>
#include <mcs/util/FMT/print_noexcept.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/cast.hpp>
#include <mcs/util/daemon.hpp>
#include <mcs/util/fopen.hpp>
#include <mcs/util/syscall/close.hpp>
#include <mcs/util/syscall/dup.hpp>
#include <mcs/util/syscall/dup2.hpp>
#include <mcs/util/syscall/fflush.hpp>
#include <mcs/util/syscall/fileno.hpp>
#include <mcs/util/syscall/read_retrying_on_interrupt.hpp>
#include <mcs/util/syscall/write_retrying_on_interrupt.hpp>
#include <mcs/util/try_make_steady_clock_deadline.hpp>
#include <memory>
#include <optional>
#include <poll.h>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/wait.h>
#include <system_error>
#include <tuple>
#include <unistd.h>
#include <utility>
#include <vector>

namespace mcs::util::daemon::detail
{
  ParsedArguments::ParsedArguments (arguments::View args)
    : _arguments {args}
    , _foreground {args.contains_any_of ({option::foreground})}
  {
    if (args.size() == 0UL)
    {
      throw std::logic_error {"daemonize: empty args!?"};
    }

    _arguments -= option::foreground;
  }

  ParsedArguments::operator arguments::View() noexcept
  {
    return _arguments.view();
  }
}

namespace mcs::serialization
{
  auto Implementation<mcs::util::daemon::detail::status::Fail>::output
    ( OArchive& archive
    , Type const& fail
    ) -> OArchive&
  {
    return save (archive, fail.reason);
  }

  auto Implementation<mcs::util::daemon::detail::status::Fail>::input
    ( IArchive& archive
    ) -> Type
  {
    auto reason {load<decltype (Type::reason)> (archive)};

    return Type {std::move (reason)};
  }
}

namespace mcs::util::daemon::detail
{
  auto write_status
    ( std::optional<int>& fd
    , Status status
    ) -> void
  {
    if (fd.has_value())
    {
      mcs::serialization::OArchive {status}.for_each_data_buffer
        ( [&] (auto buffer)
          {
            while (!buffer.empty())
            {
              buffer = buffer.subspan
                ( cast<std::size_t>
                  ( syscall::write_retrying_on_interrupt
                    (*fd, buffer.data(), buffer.size())
                  )
                );
            }
          }
        );

      syscall::close (*fd);

      fd.reset();
    }
  }

  auto close_descriptor_noexcept (int fd) noexcept -> void
  {
    try
    {
      syscall::close (fd);
    }
    catch (...) // NOLINT (bugprone-empty-catch)
    {
    }
  }

  auto make_deadline
    ( std::chrono::milliseconds timeout
    , std::string_view name
    ) -> std::chrono::steady_clock::time_point
  {
    if (timeout <= std::chrono::milliseconds::zero())
    {
      throw std::invalid_argument
        {fmt::format ("daemonize: {} must be positive", name)};
    }

    if ( auto const deadline
         { util::detail::try_make_steady_clock_deadline (timeout)
         }
       )
    {
      return *deadline;
    };

    throw std::invalid_argument
      { fmt::format ("daemonize: {} is too large", name)
      };
  }

  auto milliseconds_until
    ( std::chrono::steady_clock::time_point deadline
    ) -> int
  {
    auto const remaining {deadline - std::chrono::steady_clock::now()};
    if (remaining <= std::chrono::steady_clock::duration::zero())
    {
      return 0;
    }

    auto timeout
      {std::chrono::duration_cast<std::chrono::milliseconds> (remaining)};
    if (timeout < remaining)
    {
      ++timeout;
    }

    return cast<int>
      (std::min
        ( timeout.count()
        , static_cast<std::chrono::milliseconds::rep>
            (std::numeric_limits<int>::max())
        )
      );
  }

  auto read_status
    ( int read_fd
    , std::optional<std::chrono::steady_clock::time_point> deadline
    ) -> Status
  {
    auto bytes {std::vector<std::byte>{}};
    auto buffer {std::array<std::byte, 1 << 10>{}};

    for (;;)
    {
      if (deadline.has_value())
      {
        if (std::chrono::steady_clock::now() >= *deadline)
        {
          throw std::runtime_error {"daemonize: startup timed out"};
        }

        auto descriptor
          { pollfd
              { .fd = read_fd
              , .events = POLLIN
              , .revents = 0
              }
          };
        auto poll_result {int {0}};

        do
        {
          poll_result = ::poll
            ( std::addressof (descriptor)
            , nfds_t {1}
            , milliseconds_until (*deadline)
            );
        }
        while (poll_result < 0 && errno == EINTR);

        if (poll_result < 0)
        {
          throw std::system_error
            { errno
            , std::generic_category()
            , "daemonize: poll startup status"
            };
        }
        if (poll_result == 0)
        {
          throw std::runtime_error {"daemonize: startup timed out"};
        }
        if ((descriptor.revents & POLLNVAL) != 0)
        {
          throw std::runtime_error
            {"daemonize: invalid startup status descriptor"};
        }
        if ((descriptor.revents & (POLLIN | POLLHUP | POLLERR)) == 0)
        {
          throw std::runtime_error
            {"daemonize: unexpected startup status poll event"};
        }
        if (std::chrono::steady_clock::now() >= *deadline)
        {
          throw std::runtime_error {"daemonize: startup timed out"};
        }
      }

      auto const count
        { deadline.has_value()
          ? ::read (read_fd, buffer.data(), buffer.size())
          : syscall::read_retrying_on_interrupt
              (read_fd, buffer.data(), buffer.size())
        };

      if (count < 0)
      {
        if (errno == EINTR)
        {
          continue;
        }

        throw std::system_error
          {errno, std::generic_category(), "daemonize: read startup status"};
      }

      if (count == 0)
      {
        break;
      }

      std::ranges::copy
        ( std::span<std::byte const>
            { buffer.data(), cast<std::size_t> (count)}
        , std::back_inserter (bytes)
        );
    }

    if (bytes.empty())
    {
      throw std::runtime_error
        { "daemonize: daemon exited before reporting"
          " startup status"
        };
    }

    try
    {
      return serialization::load_from<Status> (bytes);
    }
    catch (...)
    {
      std::throw_with_nested
        (std::runtime_error {"daemonize: deserialize status bytes"});
    }
  }

  auto cleanup_child
    ( pid_t child_pid
    , std::chrono::milliseconds timeout
    ) -> CleanupResult
  {
    auto errors {std::string{}};
    auto const append_error
      { [&] (std::string message)
        {
          if (!errors.empty())
          {
            errors.append ("; ");
          }
          errors.append (message);
        }
      };

    auto const send_signal
      { [&] (int signal, std::string_view name)
        {
          if (::kill (child_pid, signal) == 0 || errno == ESRCH)
          {
            return;
          }

          append_error
            (fmt::format
              ( "{}: {}"
              , name
              , std::system_error
                  {errno, std::generic_category(), "kill"}.what()
              )
            );
        }
      };

    auto const wait_for_exit
      { [&] (std::chrono::steady_clock::time_point deadline)
          -> CleanupResult
        {
          for (;;)
          {
            auto status {int {0}};
            auto const result
              {::waitpid (child_pid, std::addressof (status), WNOHANG)};

            if (result == child_pid)
            {
              return CleanupResult
                {.complete = true, .reason = {}};
            }
            if (result < 0)
            {
              if (errno == EINTR)
              {
                if (std::chrono::steady_clock::now() >= deadline)
                {
                  return CleanupResult
                    { .complete = false
                    , .reason = "wait deadline expired"
                    };
                }

                continue;
              }

              return CleanupResult
                { .complete = false
                , .reason = fmt::format
                    ( "waitpid: {}"
                    , std::system_error
                        {errno, std::generic_category(), "waitpid"}.what()
                    )
                };
            }
            if (std::chrono::steady_clock::now() >= deadline)
            {
              return CleanupResult
                { .complete = false
                , .reason = "wait deadline expired"
                };
            }

            auto const delay
              {std::min (milliseconds_until (deadline), 10)};
            auto const poll_result {::poll (nullptr, nfds_t {0}, delay)};
            if (poll_result < 0 && errno != EINTR)
            {
              return CleanupResult
                { .complete = false
                , .reason = fmt::format
                    ( "poll: {}"
                    , std::system_error
                        {errno, std::generic_category(), "poll"}.what()
                    )
                };
            }
          }
        }
      };

    send_signal (SIGTERM, "SIGTERM");

    auto term_wait
      {wait_for_exit (make_deadline (timeout, "cleanup_timeout"))};
    if (term_wait.complete)
    {
      return term_wait;
    }
    if (term_wait.reason != "wait deadline expired")
    {
      return term_wait;
    }

    send_signal (SIGKILL, "SIGKILL");

    auto kill_wait
      {wait_for_exit (make_deadline (timeout, "cleanup_timeout"))};
    if (kill_wait.complete)
    {
      return kill_wait;
    }

    append_error (kill_wait.reason);
    return CleanupResult
      { .complete = false
      , .reason = std::move (errors)
      };
  }

  auto reserve_standard_descriptors() -> void
  {
    std::ranges::for_each
      ( std::array<int, 3> {STDIN_FILENO, STDOUT_FILENO, STDERR_FILENO}
      , [] (int descriptor)
        {
          if (::fcntl (descriptor, F_GETFD) >= 0)
          {
            return;
          }

          if (errno != EBADF)
          {
            throw std::system_error
              { errno
              , std::generic_category()
              , "daemonize: inspect standard descriptor"
              };
          }

          auto const null_fd {::open ("/dev/null", O_RDWR)};
          if (null_fd < 0)
          {
            throw std::system_error
              { errno
              , std::generic_category()
              , "daemonize: reserve standard descriptor"
              };
          }

          if (null_fd != descriptor)
          {
            auto const duplicate_result
              {::dup2 (null_fd, descriptor)};
            auto const duplicate_error {errno};
            close_descriptor_noexcept (null_fd);

            if (duplicate_result < 0)
            {
              throw std::system_error
                { duplicate_error
                , std::generic_category()
                , "daemonize: duplicate standard descriptor"
                };
            }
          }
        }
      );
  }
}

namespace mcs::util
{
  Daemon::Error::MultipleSignals::MultipleSignals()
    : mcs::Error {"Daemon::ready()/fail() must be called at most once"}
  {}

  Daemon::Error::MultipleSignals::~MultipleSignals() = default;

  namespace
  {
    auto close_noexcept (int fd) noexcept -> void
    {
      try
      {
        syscall::close (fd);
      }
      catch (...) // NOLINT (bugprone-empty-catch)
      {
      }
    }

    auto protect_status_descriptor (int& fd) -> void
    {
      if (fd > STDERR_FILENO)
      {
        return;
      }

      auto low_descriptors {std::vector<int>{}};
      low_descriptors.reserve (3);

      auto const close_low_descriptors
        { nonstd::make_scope_exit
          ( [&]() noexcept
            {
              std::ranges::for_each (low_descriptors, close_noexcept);
            }
          )
        };

      auto duplicate {syscall::dup (fd)};

      while (! (duplicate > STDERR_FILENO))
      {
        low_descriptors.emplace_back (duplicate);
        duplicate = syscall::dup (fd);
      }

      auto const original {fd};
      fd = duplicate;

      syscall::close (original);
    }

    auto detach_standard_streams() -> void
    {
      syscall::fflush (stdout);
      syscall::fflush (stderr);

      auto null_stream {util::fopen ("/dev/null", "r+")};
      auto const null_fd {syscall::fileno (null_stream.get())};

      std::ignore = syscall::dup2 (null_fd, STDIN_FILENO);
      std::ignore = syscall::dup2 (null_fd, STDOUT_FILENO);
      std::ignore = syscall::dup2 (null_fd, STDERR_FILENO);

      if (! (null_fd > STDERR_FILENO))
      {
        auto const source_fd
          { null_fd == STDIN_FILENO ? STDOUT_FILENO : STDIN_FILENO
          };

        null_stream.reset();
        std::ignore = syscall::dup2 (source_fd, null_fd);
      }
    }
  }

  auto Daemon::fail (std::string reason) -> void
  {
    if (_ready)
    {
      FMT::print_noexcept
        ( stderr
        , "daemonize: runtime failure: {}\n"
        , reason
        );
      return;
    }

    if (_write_end.has_value())
    {
      daemon::detail::write_status
        ( _write_end
        , daemon::detail::status::Fail {std::move (reason)}
        );
    }
    else
    {
      _foreground_failure_reason.emplace (std::move (reason));
    }
  }

  auto Daemon::ready() -> void
  {
    if (_write_end.has_value())
    {
      protect_status_descriptor (*_write_end);
      detach_standard_streams();
    }

    if (!_signal_pending)
    {
      throw Error::MultipleSignals{};
    }

    daemon::detail::write_status
      ( _write_end
      , daemon::detail::status::Ready{}
      );
    _ready = true;
  }
}
