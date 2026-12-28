// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <filesystem>
#include <gtest/gtest.h>
#include <mcs/serialization/IArchive.hpp>
#include <mcs/serialization/OArchive.hpp>
#include <mcs/serialization/STD/filesystem/path.hpp>
#include <mcs/serialization/error/Load.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/util/AbsolutePath.hpp>
#include <ranges>
#include <stdexcept>
#include <string>
#include <tuple>

namespace
{
  using mcs::tiered_storage::artifact::Path;

  [[nodiscard]] auto deserialize_path
    ( std::filesystem::path const& value
    ) -> Path
  {
    auto const output {mcs::serialization::OArchive {value}};
    auto const bytes {output.bytes()};
    auto input {mcs::serialization::IArchive {bytes}};

    return mcs::serialization::load<Path> (input);
  }

  TEST (TieredStoragePath, deserializes_absolute_path)
  {
    EXPECT_EQ
      ( deserialize_path ("/mount/a/b").path()
      , std::filesystem::path {"/mount/a/b"}
      );
  }

  TEST (TieredStoragePath, accepts_valid_utf8)
  {
    auto const native {std::filesystem::path {"/mount/utf8-\xc3\xa4"}};
    auto const path {Path {mcs::util::AbsolutePath {native}}};

    EXPECT_EQ (path.path(), native);
    EXPECT_EQ (deserialize_path (native).path(), native);
  }

  TEST (TieredStoragePath, rejects_invalid_utf8)
  {
    auto const malformed
      { std::array<std::string, 5>
        { std::string {"/mount/"} + "\xff"
        , std::string {"/mount/"} + "\xc3"
        , std::string {"/mount/"} + "\xc0\xaf"
        , std::string {"/mount/"} + "\xed\xa0\x80"
        , std::string {"/mount/"} + "\xf4\x90\x80\x80"
        }
      };

    std::ranges::for_each
      ( malformed
      , [] (std::string const& value)
        {
          auto const native {std::filesystem::path {value}};

          mcs::testing::require_exception
            ( [&]
              {
                std::ignore = Path {mcs::util::AbsolutePath {native}};
              }
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ("tiered-storage paths must contain valid UTF-8")
            );

          mcs::testing::require_exception
            ( [&]
              {
                std::ignore = deserialize_path (native);
              }
            , mcs::testing::assert_type_or_derived_type
                < mcs::serialization::error::Load
                >()
            , mcs::testing::assert_type_and_what<std::invalid_argument>
                ("tiered-storage paths must contain valid UTF-8")
            );
        }
      );
  }

  TEST (TieredStoragePath, serializes_absolute_path)
  {
    auto const path {Path {mcs::util::AbsolutePath {"/mount/a/b"}}};
    auto const output {mcs::serialization::OArchive {path}};
    auto const bytes {output.bytes()};
    auto input {mcs::serialization::IArchive {bytes}};

    EXPECT_EQ
      ( mcs::serialization::load<Path> (input).path()
      , std::filesystem::path {"/mount/a/b"}
      );
  }

  TEST (TieredStoragePath, rejects_relative_paths)
  {
    mcs::testing::require_exception
      ( []
        {
          std::ignore = Path {mcs::util::AbsolutePath {"relative/a"}};
        }
      , mcs::testing::assert_type_and_what
          < mcs::util::AbsolutePath::Error::MustBeAbsolute
          > ("\"relative/a\" must be absolute")
      );
    mcs::testing::require_exception
      ( []
        {
          std::ignore = deserialize_path ("relative/a");
        }
      , mcs::testing::assert_type_and_what<mcs::serialization::error::Load>
          ( "serialization::error::Load"
          )
      );
  }

  TEST (TieredStoragePath, preserves_embedded_null_bytes)
  {
    auto value {std::string {"/mount/file"}};
    value.push_back ('\0');
    value += "suffix";
    auto const native {std::filesystem::path {value}};
    auto const path {Path {mcs::util::AbsolutePath {native}}};
    EXPECT_EQ (path.path(), native);
    EXPECT_EQ (deserialize_path (native).path(), native);

    auto const output {mcs::serialization::OArchive {path}};
    auto const bytes {output.bytes()};
    auto input {mcs::serialization::IArchive {bytes}};
    EXPECT_EQ (mcs::serialization::load<Path> (input).path(), native);
  }
}
