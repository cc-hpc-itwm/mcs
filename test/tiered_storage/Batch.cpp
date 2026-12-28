// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <filesystem>
#include <gtest/gtest.h>
#include <mcs/serialization/IArchive.hpp>
#include <mcs/serialization/OArchive.hpp>
#include <mcs/serialization/STD/unordered_map.hpp>
#include <mcs/serialization/STD/unordered_set.hpp>
#include <mcs/serialization/STD/variant.hpp>
#include <mcs/serialization/error/Load.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/service/Artifacts.hpp>
#include <mcs/tiered_storage/service/Error.hpp>
#include <mcs/tiered_storage/service/Paths.hpp>
#include <mcs/tiered_storage/service/batch/error/MustNotBeEmpty.hpp>
#include <mcs/tiered_storage/service/batch/error/MustNotContainDuplicates.hpp>
#include <mcs/tiered_storage/service/error/Invalid.hpp>
#include <mcs/util/AbsolutePath.hpp>
#include <ranges>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace
{
  template<typename Exception, typename Operation>
    auto require_service_validation
      ( Operation operation
      , std::string const& message
      ) -> void
  {
    using ServiceError = mcs::tiered_storage::service::Error;
    using Invalid = mcs::tiered_storage::service::error::Invalid;

    static_assert (std::is_base_of_v<Invalid, Exception>);
    static_assert (std::is_base_of_v<ServiceError, Exception>);

    mcs::testing::require_exception
      ( operation
      , mcs::testing::Assert<ServiceError>
        { [&] (ServiceError const& caught)
          {
            EXPECT_NE (dynamic_cast<Exception const*> (&caught), nullptr)
              << caught.what();
            EXPECT_NE (dynamic_cast<Invalid const*> (&caught), nullptr)
              << caught.what();
            EXPECT_STREQ (caught.what(), message.c_str());
          }
        }
      );

    mcs::testing::require_exception
      ( operation
      , mcs::testing::Assert<Invalid>
        { [&] (Invalid const& caught)
          {
            EXPECT_NE
              ( dynamic_cast<Exception const*> (&caught)
              , nullptr
              ) << caught.what()
              ;
            EXPECT_STREQ (caught.what(), message.c_str());
          }
        }
      );
  }

  template<typename T>
    concept exposes_storage = requires (T const& value)
    {
      value.storage();
    };

  template<typename Batch>
    using Storage = std::conditional_t
      < std::is_same_v<Batch, mcs::tiered_storage::service::Artifacts>
      , std::unordered_map
        < mcs::tiered_storage::artifact::Path
        , mcs::tiered_storage::artifact::Persistence
        >
      , std::unordered_set<mcs::tiered_storage::artifact::Path>
      >;

  template<typename Batch>
    [[nodiscard]] auto entry
      ( std::string const& path
      ) -> typename Storage<Batch>::value_type
  {
    auto location
      { mcs::tiered_storage::artifact::Path
        { mcs::util::AbsolutePath {std::filesystem::path {"/"} / path}
        }
      };

    if constexpr
      ( std::is_same_v<Batch, mcs::tiered_storage::service::Artifacts>
      )
    {
      return typename Storage<Batch>::value_type
        { std::move (location)
        , mcs::tiered_storage::artifact::Persistence
          { mcs::tiered_storage::artifact::persistence::Persistent{}
          }
        };
    }
    else
    {
      return location;
    }
  }

  template<typename Batch>
    struct TieredStorageBatch : ::testing::Test
  {};

  using Batches = ::testing::Types
    < mcs::tiered_storage::service::Artifacts
    , mcs::tiered_storage::service::Paths
    >;
  TYPED_TEST_SUITE (TieredStorageBatch, Batches);
}

namespace
{
  TYPED_TEST (TieredStorageBatch, implicitly_accepts_stl_containers)
  {
    using Storage = Storage<TypeParam>;
    using Base = mcs::tiered_storage::service::Batch<Storage>;

    static_assert (std::is_base_of_v<Base, TypeParam>);
    static_assert (!std::is_convertible_v<TypeParam*, Base*>);
    static_assert (!exposes_storage<TypeParam>);
    static_assert (std::is_convertible_v<Storage const&, TypeParam>);
    static_assert (std::is_convertible_v<Storage&&, TypeParam>);
    static_assert (!std::ranges::range<TypeParam>);
    static_assert (!std::ranges::range<TypeParam const>);

    auto values {Storage {entry<TypeParam> ("a"), entry<TypeParam> ("b")}};
    auto const check
      { [] (TypeParam) noexcept
        {
        }
      };

    check (std::as_const (values));
    check (std::move (values));
  }

  TYPED_TEST (TieredStorageBatch, accepts_initializer_lists_and_copies)
  {
    auto const batch
      { TypeParam {entry<TypeParam> ("a"), entry<TypeParam> ("b")}
      };

    auto const copy {batch};
    auto const check
      { [] (TypeParam) noexcept
        {
        }
      };

    check (copy);
  }

  TYPED_TEST (TieredStorageBatch, validation_has_service_and_invalid_bases)
  {
    using MustNotBeEmpty
      = mcs::tiered_storage::service::batch::error::MustNotBeEmpty
      ;
    using MustNotContainDuplicates
      = mcs::tiered_storage::service::batch::error::MustNotContainDuplicates
      ;

    require_service_validation<MustNotBeEmpty>
      ( []
        {
          std::ignore = TypeParam{};
        }
      , "artifact batch must not be empty"
      );

    require_service_validation<MustNotContainDuplicates>
      ( []
        {
          std::ignore = TypeParam
            { entry<TypeParam> ("a")
            , entry<TypeParam> ("a")
            };
        }
      , "artifact batch contains duplicate paths"
      );
  }

  TYPED_TEST (TieredStorageBatch, rejects_empty_batches)
  {
    using mcs::tiered_storage::service::batch::error::MustNotBeEmpty;

    mcs::testing::require_exception
      ( []
        {
          std::ignore = TypeParam{};
        }
      , mcs::testing::assert_type_and_what<MustNotBeEmpty>
          ( "artifact batch must not be empty"
          )
      );
    mcs::testing::require_exception
      ( []
        {
          std::ignore = TypeParam {Storage<TypeParam>{}};
        }
      , mcs::testing::assert_type_and_what<MustNotBeEmpty>
          ( "artifact batch must not be empty"
          )
      );
  }

  TYPED_TEST (TieredStorageBatch, rejects_duplicate_initializer_list_entries)
  {
    using MustNotContainDuplicates
      = mcs::tiered_storage::service::batch::error::MustNotContainDuplicates
      ;

    mcs::testing::require_exception
      ( []
        {
          std::ignore = TypeParam
            { entry<TypeParam> ("a")
            , entry<TypeParam> ("a")
            };
        }
      , mcs::testing::assert_type_and_what<MustNotContainDuplicates>
          ( "artifact batch contains duplicate paths"
          )
      );
  }

  TYPED_TEST (TieredStorageBatch, rejects_normalized_duplicate_locations)
  {
    using MustNotContainDuplicates
      = mcs::tiered_storage::service::batch::error::MustNotContainDuplicates
      ;

    mcs::testing::require_exception
      ( []
        {
          std::ignore = TypeParam
            { entry<TypeParam> ("a")
            , entry<TypeParam> ("./a")
            };
        }
      , mcs::testing::assert_type_and_what<MustNotContainDuplicates>
          ( "artifact batch contains duplicate paths"
          )
      );

    mcs::testing::require_exception
      ( []
        {
          auto const storage
            { Storage<TypeParam>
              { entry<TypeParam> ("a")
              , entry<TypeParam> ("./a")
              }
            };

          std::ignore = TypeParam {storage};
        }
      , mcs::testing::assert_type_and_what<MustNotContainDuplicates>
          ( "artifact batch contains duplicate paths"
          )
      );
  }

  TYPED_TEST (TieredStorageBatch, deserialization_preserves_batch_errors)
  {
    using mcs::tiered_storage::service::batch::error::MustNotBeEmpty;
    using MustNotContainDuplicates
      = mcs::tiered_storage::service::batch::error::MustNotContainDuplicates
      ;
    auto const empty {Storage<TypeParam>{}};
    auto const empty_bytes {mcs::serialization::OArchive {empty}.bytes()};
    auto empty_archive {mcs::serialization::IArchive {empty_bytes}};

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = mcs::serialization::load<TypeParam> (empty_archive);
        }
      , mcs::testing::assert_type_and_what<mcs::serialization::error::Load>
          ( "serialization::error::Load"
          )
      , mcs::testing::assert_type_and_what<MustNotBeEmpty>
          ( "artifact batch must not be empty"
          )
      );

    auto const duplicates
      { Storage<TypeParam> {entry<TypeParam> ("a"), entry<TypeParam> ("./a")}
      };
    auto const duplicate_bytes
      { mcs::serialization::OArchive {duplicates}.bytes()
      };

    auto duplicate_archive {mcs::serialization::IArchive {duplicate_bytes}};

    mcs::testing::require_exception
      ( [&]
        {
          std::ignore = mcs::serialization::load<TypeParam>
            ( duplicate_archive
            );
        }
      , mcs::testing::assert_type_and_what<mcs::serialization::error::Load>
          ( "serialization::error::Load"
          )
      , mcs::testing::assert_type_and_what<MustNotContainDuplicates>
          ( "artifact batch contains duplicate paths"
          )
      );
  }
}
