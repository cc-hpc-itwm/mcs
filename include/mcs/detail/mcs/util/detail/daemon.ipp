// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <chrono>
#include <cstdlib>
#include <exception>
#include <fmt/format.h>
#include <functional>
#include <mcs/serialization/OArchive.hpp>
#include <mcs/serialization/STD/variant.hpp>
#include <mcs/util/FMT/STD/exception.hpp>
#include <mcs/util/arguments/Owned.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/overloaded.hpp>
#include <mcs/util/syscall/close.hpp>
#include <mcs/util/syscall/fork.hpp>
#include <mcs/util/syscall/pipe.hpp>
#include <mcs/util/syscall/setsid.hpp>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <sys/wait.h>
#include <tuple>
#include <unistd.h>
#include <utility>
#include <variant>

namespace mcs::util::daemon::detail
{
  struct ParsedArguments
  {
    [[nodiscard]] explicit ParsedArguments (arguments::View);
    [[nodiscard]] operator arguments::View() noexcept;
    [[nodiscard]] constexpr auto foreground() const noexcept -> bool;

  private:
    arguments::Owned _arguments;
    bool _foreground;
  };
}

namespace mcs::util::daemon::detail
{
  namespace status
  {
    struct Ready{};
    struct Fail
    {
      std::string reason{};
    };
  }

  using Status = std::variant<status::Ready, status::Fail>;

  auto write_status (std::optional<int>&, Status) -> void;
  auto close_descriptor_noexcept (int) noexcept -> void;
  auto reserve_standard_descriptors() -> void;

  [[nodiscard]] auto make_deadline
    ( std::chrono::milliseconds
    , std::string_view
    ) -> std::chrono::steady_clock::time_point;

  [[nodiscard]] auto milliseconds_until
    ( std::chrono::steady_clock::time_point
    ) -> int;

  [[nodiscard]] auto read_status
    ( int
    , std::optional<std::chrono::steady_clock::time_point>
    ) -> Status;

  struct CleanupResult
  {
    bool complete;
    std::string reason;
  };

  [[nodiscard]] auto cleanup_child
    ( pid_t
    , std::chrono::milliseconds
    ) -> CleanupResult;
}

namespace mcs::serialization
{
  template<>
    struct Implementation<mcs::util::daemon::detail::status::Fail>
  {
    using Type = mcs::util::daemon::detail::status::Fail;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

namespace mcs::util
{
  constexpr Daemon::Daemon (int write_end)
    : _write_end {write_end}
  {}

  template<is_daemonized_main_implementation Main>
    auto Daemon::run (arguments::View args, Main&& main_implementation) -> int
    {
      auto const result
        { std::invoke
          ( std::forward<Main> (main_implementation)
          , args
          , *this
          )
        };

      if (_signal_pending)
      {
        fail ("daemon startup finished without calling ready() or fail()");
      }

      if (_foreground_failure_reason.has_value())
      {
        throw std::runtime_error
          { fmt::format
            ( "daemonize: startup failed: {}"
            , *_foreground_failure_reason
            )
          };
      }

      return result;
    }

  template<is_daemonized_main_implementation Main>
    auto daemonize
      ( arguments::View args
      , Main&& main_implementation
      ) -> int
    {
      return daemon::detail::daemonize
        ( args
        , nullptr
        , std::forward<Main> (main_implementation)
        );
    }

  template<is_daemonized_main_implementation Main>
    auto daemonize
      ( arguments::View args
      , daemon::Options const& options
      , Main&& main_implementation
      ) -> int
    {
      return daemon::detail::daemonize
        ( args
        , std::addressof (options)
        , std::forward<Main> (main_implementation)
        );
    }

  namespace daemon::detail
  {
    template<is_daemonized_main_implementation Main>
      auto daemonize
        ( arguments::View args
        , daemon::Options const* options
        , Main&& main_implementation
        ) -> int
      {
        if (options != nullptr)
        {
          std::ignore = make_deadline
            (options->startup_timeout, "startup_timeout");
          std::ignore = make_deadline
            (options->cleanup_timeout, "cleanup_timeout");
        }

        auto parsed_arguments {ParsedArguments {args}};
        if (parsed_arguments.foreground())
        {
          auto daemon {Daemon{}};

          return daemon.run
            ( parsed_arguments
            , std::forward<Main> (main_implementation)
            );
        }

        auto const pipe {syscall::pipe()};
        auto child_pid {pid_t {-1}};
        try
        {
          child_pid = syscall::fork();
        }
        catch (...)
        {
          close_descriptor_noexcept (pipe.read());
          close_descriptor_noexcept (pipe.write());
          throw;
        }

        if (child_pid > 0)
        {
          auto read_fd {pipe.read()};
          try
          {
            syscall::close (pipe.write());

            auto const deadline
              { options == nullptr
                ? std::optional<std::chrono::steady_clock::time_point>{}
                : make_deadline
                    (options->startup_timeout, "startup_timeout")
              };

            auto const startup_status {read_status (read_fd, deadline)};
            syscall::close (read_fd);
            read_fd = -1;

            return std::visit
              ( overloaded
                { [] (status::Ready) noexcept -> int
                  {
                    return EXIT_SUCCESS;
                  }
                , [] (status::Fail fail) -> int
                  {
                    throw std::runtime_error
                      { fmt::format ( "daemonize: startup failed: {}"
                                    , fail.reason
                                    )
                      };
                  }
                }
              , startup_status
              );
          }
          catch (...)
          {
            auto const startup_failure {std::current_exception()};
            if (read_fd >= 0)
            {
              try
              {
                syscall::close (read_fd);
              }
              catch (...) // NOLINT (bugprone-empty-catch)
              {
              }
            }

            if (options != nullptr)
            {
              auto const cleanup
                {cleanup_child (child_pid, options->cleanup_timeout)};
              if (!cleanup.complete)
              {
                throw std::runtime_error
                  { fmt::format
                      ( "daemonize: startup failed ({}); incomplete child"
                        " cleanup for pid {}: {}"
                      , startup_failure
                      , child_pid
                      , cleanup.reason
                      )
                  };
              }
            }

            std::rethrow_exception (startup_failure);
          }
        }

        auto daemon {Daemon {pipe.write()}};

        try
        {
          syscall::close (pipe.read());
          reserve_standard_descriptors();
          std::ignore = syscall::setsid();

          return daemon.run
            ( parsed_arguments
            , std::forward<Main> (main_implementation)
            );
        }
        catch (...)
        {
          daemon.fail (fmt::format ("{}", std::current_exception()));

          return EXIT_FAILURE;
        }
      }
  }


  template< is_help_implementation Help
          , is_daemonized_main_implementation Main
          >
    auto daemonize
      ( int argc
      , char const** argv
      , Help&& help
      , Main&& main_implementation
      ) noexcept -> int
    {
      return main
        ( argc
        , argv
        , std::forward<Help> (help)
        , [&] (arguments::View args) -> int
          {
            return daemonize
              ( args
              , std::forward<Main> (main_implementation)
              );
          }
        );
    }
}

namespace mcs::util::daemon::detail
{
  constexpr auto ParsedArguments::foreground() const noexcept -> bool
  {
    return _foreground;
  }
}
