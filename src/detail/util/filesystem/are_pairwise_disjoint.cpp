// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <functional>
#include <iterator>
#include <mcs/util/are_pairwise_disjoint.hpp>
#include <numeric>
#include <ranges>
#include <span>
#include <system_error>
#include <utility>
#include <vector>

namespace
{
  [[nodiscard]] auto resolve_component
    ( std::filesystem::path resolved
    , std::filesystem::path const& component
    ) -> std::filesystem::path
  {
    auto const candidate {resolved / component};
    auto const status
      { std::invoke
          ( [&candidate]
            {
              auto error {std::error_code{}};
              auto const _status
                { std::filesystem::symlink_status (candidate, error)
                };

              if (error && error != std::errc::no_such_file_or_directory)
              {
                throw std::filesystem::filesystem_error
                  {"symlink_status", candidate, error};
              }

              return _status;
            }
          )
      };

    if (std::filesystem::is_symlink (status))
    {
      return std::filesystem::canonical (candidate);
    }

    if (component == "..")
    {
      return resolved.parent_path();
    }

    if (component.empty() || component == ".")
    {
      return resolved;
    }

    return candidate;
  }

  [[nodiscard]] auto resolve
    ( std::filesystem::path const& path
    ) -> std::filesystem::path
  {
    if (  path.empty()
       || path.native().find ('\0') != std::filesystem::path::string_type::npos
       )
    {
      throw std::filesystem::filesystem_error
        { "path must be nonempty and contain no null bytes"
        , path
        , std::make_error_code (std::errc::invalid_argument)
        };
    }

    auto const absolute {std::filesystem::absolute (path)};
    auto const components {absolute.relative_path()};

    return std::accumulate
      ( std::begin (components)
      , std::end (components)
      , absolute.root_path()
      , [&] ( std::filesystem::path resolved
            , std::filesystem::path const& component
            )
        {
          try
          {
            return resolve_component (std::move (resolved), component);
          }
          catch (std::filesystem::filesystem_error const& error)
          {
            throw std::filesystem::filesystem_error
              { "resolve path"
              , path
              , error.path1()
              , error.code()
              };
          }
        }
      );
  }
}

namespace mcs::util
{
  auto are_pairwise_disjoint
    ( std::span<std::filesystem::path const> paths
    ) -> bool
  {
    auto resolved {std::vector<std::filesystem::path>{}};
    resolved.reserve (paths.size());
    std::ranges::transform (paths, std::back_inserter (resolved), resolve);

    return std::ranges::all_of
      ( std::views::iota (std::size_t{}, resolved.size())
      , [&] (std::size_t first)
        {
          auto const& left {resolved[first]};

          return std::ranges::all_of
            ( std::views::iota (first + 1, resolved.size())
            , [&] (std::size_t second)
              {
                auto const& right {resolved[second]};
                auto const mismatch {std::ranges::mismatch (left, right)};
                return mismatch.in1 != left.end()
                    && mismatch.in2 != right.end()
                    ;
              }
            );
        }
      );
  }
}
