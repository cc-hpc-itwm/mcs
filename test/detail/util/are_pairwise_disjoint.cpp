// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <filesystem>
#include <gtest/gtest.h>
#include <mcs/testing/UniqTemporaryDirectory.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/util/are_pairwise_disjoint.hpp>
#include <string>
#include <system_error>
#include <tuple>

namespace
{
  TEST (UtilAreDisjoint, compares_resolved_components_in_both_directions)
  {
    auto const temporary {mcs::testing::UniqTemporaryDirectory {"Disjoint"}};
    auto const root {temporary.path()};
    auto const local {root / "local"};
    auto const sibling {root / "local-other"};
    auto const alias {root / "alias"};
    auto const chain {root / "chain"};

    std::filesystem::create_directories (local / "directory");
    std::filesystem::create_directories (sibling);
    std::filesystem::create_directory_symlink (local / "directory", alias);
    std::filesystem::create_directory_symlink ("alias", chain);

    struct Case
    {
      std::filesystem::path first;
      std::filesystem::path second;
      bool disjoint;
    };

    std::ranges::for_each
      ( std::array
        { Case
          { .first = local
          , .second = local / ""
          , .disjoint = false
          }
        , Case
          { .first = local
          , .second = sibling
          , .disjoint = true
          }
        , Case
          { .first = local
          , .second = local / "missing"
          , .disjoint = false
          }
        , Case
          { .first = root / "missing"
          , .second = root / "missing/child/grandchild"
          , .disjoint = false
          }
        , Case
          { .first = local
          , .second = root / "missing/.././local"
          , .disjoint = false
          }
        , Case
          { .first = root.root_path()
          , .second = local
          , .disjoint = false
          }
        , Case
          { .first = local
          , .second = chain / "missing"
          , .disjoint = false
          }
        , Case
          { .first = local
          , .second = chain / ".."
          , .disjoint = false
          }
        , Case
          { .first = "."
          , .second = std::filesystem::current_path()
          , .disjoint = false
          }
        }
      , [] (Case const& test)
        {
          SCOPED_TRACE (test.first.string() + " and " + test.second.string());
          EXPECT_EQ
            ( mcs::util::are_pairwise_disjoint (test.first, test.second)
            , test.disjoint
            );
          EXPECT_EQ
            ( mcs::util::are_pairwise_disjoint (test.second, test.first)
            , test.disjoint
            );
        }
      );
  }

  TEST (UtilAreDisjoint, span_and_pack_detect_duplicate_paths)
  {
    auto const temporary {mcs::testing::UniqTemporaryDirectory {"Disjoint"}};
    auto const root {temporary.path()};
    auto const local {root / "local"};
    auto const backing {root / "backing"};
    auto const paths {std::array {backing, local, local}};

    EXPECT_TRUE (mcs::util::are_pairwise_disjoint());
    EXPECT_TRUE (mcs::util::are_pairwise_disjoint (root));
    EXPECT_FALSE (mcs::util::are_pairwise_disjoint (paths));
    EXPECT_FALSE (mcs::util::are_pairwise_disjoint (backing, local, local));
  }

  TEST (UtilAreDisjoint, rejects_dangling_and_cyclic_symlinks)
  {
    auto const temporary {mcs::testing::UniqTemporaryDirectory {"Disjoint"}};
    auto const root {temporary.path()};
    auto const resolved_root {std::filesystem::canonical (root)};
    auto const dangling {root / "dangling"};
    auto const cyclic {root / "cyclic"};
    auto const alias {root / "alias"};
    auto const resolved_dangling {resolved_root / dangling.filename()};
    auto const resolved_cyclic {resolved_root / cyclic.filename()};

    std::filesystem::create_directory_symlink ("missing", dangling);
    std::filesystem::create_directory_symlink ("cyclic", cyclic);
    std::filesystem::create_directory_symlink (".", alias);

    auto const check
      { [&]
        ( std::filesystem::path const& path
        , std::filesystem::path const& failing_path
        , std::errc code
        )
        {
          mcs::testing::require_exception
            ( [&]
              {
                std::ignore = mcs::util::are_pairwise_disjoint (root, path);
              }
            , mcs::testing::Assert<std::filesystem::filesystem_error>
              { [&] (auto const& error)
                {
                  EXPECT_EQ (error.path1(), path);
                  EXPECT_EQ (error.path2(), failing_path);
                  EXPECT_EQ (error.code(), code);
                }
              }
            );
        }
      };

    check
      (dangling, resolved_dangling, std::errc::no_such_file_or_directory);
    check
      ( dangling / "child"
      , resolved_dangling
      , std::errc::no_such_file_or_directory
      );
    check
      (cyclic, resolved_cyclic, std::errc::too_many_symbolic_link_levels);

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore
            = mcs::util::are_pairwise_disjoint (root, alias / "dangling");
        }
      , mcs::testing::Assert<std::filesystem::filesystem_error>
        { [&] (auto const& error)
          {
            EXPECT_EQ (error.path1(), alias / "dangling");
            EXPECT_EQ (error.path2(), resolved_dangling);
            EXPECT_EQ
              (error.code(), std::errc::no_such_file_or_directory);
            auto const message {std::string {error.what()}};
            EXPECT_NE
              ( message.find ((alias / "dangling").string())
              , std::string::npos
              );
            EXPECT_NE
              (message.find (resolved_dangling.string()), std::string::npos);
          }
        }
      );
  }

  TEST (UtilAreDisjoint, rejects_empty_and_null_containing_paths)
  {
    auto const check
      { [] (std::filesystem::path const& path)
        {
          mcs::testing::require_exception
            ( [&]
              {
                std::ignore = mcs::util::are_pairwise_disjoint (path);
              }
            , mcs::testing::Assert<std::filesystem::filesystem_error>
              { [&] (auto const& error)
                {
                  EXPECT_EQ (error.path1(), path);
                  EXPECT_EQ (error.code(), std::errc::invalid_argument);
                }
              }
            );
        }
      };

    check (std::filesystem::path{});
    check (std::filesystem::path {std::string {"x\0y", 3}});
  }
}
