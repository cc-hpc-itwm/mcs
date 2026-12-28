// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <chrono>
#include <exception>
#include <filesystem>
#include <fmt/format.h>
#include <mcs/tiered_storage/bin/control/Options.hpp>
#include <mcs/tiered_storage/bin/socket_path.hpp>
#include <mcs/util/AbsolutePath.hpp>
#include <mcs/util/cast.hpp>
#include <mcs/util/command_line/Parsed.hpp>
#include <mcs/util/read/ParseError.hpp>
#include <mcs/util/read/integer.hpp>
#include <mcs/util/read/read.hpp>
#include <mcs/util/read/split_at_last_whitespace.hpp>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace mcs::tiered_storage::bin::control
{
  namespace
  {
    namespace command_line_option
    {
      using control::option::control_path;
      using control::option::output;
      using control::option::path;
      using control::option::path_persistence;
      using control::option::timeout_milliseconds;
    }
  }

  auto schema() -> util::command_line::Schema
  {
    return util::command_line::Schema{}
      . add (command_line_option::control_path)
      . add (command_line_option::output)
      ;
  }

  Options::Options (util::command_line::Parsed parsed)
    : _parsed {std::move (parsed)}
    , _output
      { _parsed.value_or
        ( command_line_option::output
        , [] (std::string_view value)
          {
            return util::read::read<Output> (value);
          }
        , Output {output::Human{}}
        )
      }
    , _socket
      { bin::socket_path (_parsed.at (command_line_option::control_path))
      }
  {}

  auto Options::output() const noexcept -> Output const&
  {
    return _output;
  }

  auto Options::socket_path() const -> std::filesystem::path
  {
    return _socket;
  }

  auto Options::retry() const -> bool
  {
    return _parsed.flag (control::option::retry);
  }

  auto Options::correlation_id
    (
    ) const -> service::wait::CorrelationID
  {
    return _parsed.value_or
      ( option::correlation_id
      , [] (std::string_view value)
        {
          return service::wait::CorrelationID {std::string {value}};
        }
      , service::wait::CorrelationID {"default"}
      );
  }

  auto Options::wait_id() const -> service::wait::ID
  {
    return service::wait::ID {std::string {_parsed.at (option::wait_id)}};
  }

  auto Options::timeout() const -> std::chrono::milliseconds
  {
    return _parsed.value_or
      ( command_line_option::timeout_milliseconds
      , [] (std::string_view value)
        {
          auto const invalid_timeout_argument
            { []
              {
                return std::invalid_argument
                  { fmt::format
                    ( "--{} must be a non-negative integer"
                    , command_line_option::timeout_milliseconds
                    )
                  };
              }
            };

          using Count = std::chrono::milliseconds::rep;
          using UnsignedCount = std::make_unsigned_t<Count>;

          try
          {
            return std::chrono::milliseconds
              { util::cast<Count>
                ( util::read::read<UnsignedCount> (value.data(), value.size())
                )
              };
          }
          catch (util::read::ParseError const&)
          {
            std::throw_with_nested (invalid_timeout_argument());
          }
          catch (util::CastOutOfRange const&)
          {
            std::throw_with_nested (invalid_timeout_argument());
          }
        }
      , std::chrono::milliseconds::max()
      );
  }

  auto Options::paths() const -> std::unordered_set<artifact::Path>
  {
    auto const& paths {_parsed.occurrences (command_line_option::path)};

    auto result {std::unordered_set<artifact::Path>{}};
    result.reserve (paths.size());

    std::ranges::for_each
      ( paths
      , [&] (auto const& occurrence)
        {
          if ( ! result.emplace
                 ( mcs::util::AbsolutePath {occurrence.front()}
                 ).second
             )
          {
            throw std::invalid_argument
              { fmt::format ("duplicate --{}", command_line_option::path)
              };
          }
        }
      );

    return result;
  }

  auto Options::artifacts
    (
    ) const -> std::unordered_map<artifact::Path, artifact::Persistence>
  {
    auto const& parameters
      { _parsed.occurrences (command_line_option::path_persistence)
      };

    auto result
      { std::unordered_map<artifact::Path, artifact::Persistence>{}
      };
    result.reserve (parameters.size());

    std::ranges::for_each
      ( parameters
      , [&] (auto const& occurrence)
        {
          auto const fields
            { util::read::split_at_last_whitespace (occurrence.front())
            };

          if ( ! result.emplace
                 ( artifact::Path {mcs::util::AbsolutePath {fields.prefix}}
                 , util::read::read<artifact::Persistence>
                     ( fields.suffix.data()
                     , fields.suffix.size()
                     )
                 ).second
            )
          {
            throw std::invalid_argument
              { fmt::format
                ( "duplicate --{}"
                , command_line_option::path_persistence
                )
              };
          }
        }
      );

    return result;
  }
}
