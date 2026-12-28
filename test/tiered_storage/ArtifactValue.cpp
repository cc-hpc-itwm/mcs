// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <array>
#include <artifact/detail/StateFactory.hpp>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <fmt/format.h>
#include <gtest/gtest.h>
#include <mcs/Error.hpp>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/serialization/IArchive.hpp>
#include <mcs/serialization/OArchive.hpp>
#include <mcs/serialization/STD/filesystem/path.hpp>
#include <mcs/serialization/STD/optional.hpp>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/testing/require_exception.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/artifact/State.hpp>
#include <mcs/tiered_storage/service/Error.hpp>
#include <mcs/tiered_storage/service/Result.hpp>
#include <mcs/tiered_storage/service/Results.hpp>
#include <mcs/tiered_storage/service/batch/error/MustNotBeEmpty.hpp>
#include <mcs/tiered_storage/service/batch/error/MustNotContainDuplicates.hpp>
#include <mcs/tiered_storage/service/error/Diagnostic.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Code.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Native.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Text.hpp>
#include <mcs/tiered_storage/service/error/failed/Unbacked.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/File.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/FileTypeMismatch.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/Links.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Unknown.hpp>
#include <mcs/util/AbsolutePath.hpp>
#include <new>
#include <optional>
#include <service/detail/ResultFactory.hpp>
#include <string>
#include <system_error>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <variant>
#include <vector>

namespace
{
  using mcs::tiered_storage::artifact::Path;
  using mcs::tiered_storage::artifact::detail::StateFactory;
  using mcs::tiered_storage::service::Result;
  using mcs::tiered_storage::service::Results;
  using mcs::tiered_storage::service::detail::ResultFactory;

  [[nodiscard]] auto absolute_location
    ( std::filesystem::path path
    ) -> Path
  {
    return Path {mcs::util::AbsolutePath {std::move (path)}};
  }

  [[nodiscard]] auto artifact_path
    ( std::filesystem::path relative_path
    ) -> Path
  {
    return Path
      { mcs::util::AbsolutePath
        { std::filesystem::path {"/artifact-value-test"} / relative_path
        }
      };
  }

  template<typename Expected, typename Visitable>
    [[nodiscard]] auto get_if (Visitable const& value) -> Expected const*
  {
    return value.visit
      ( [] (auto const& alternative) noexcept -> Expected const*
        {
          if constexpr
            ( std::is_same_v<Expected, std::decay_t<decltype (alternative)>>
            )
          {
            return &alternative;
          }

          return nullptr;
        }
      );
  }

  template<typename Type>
    auto require_nonintrusive_serialization() noexcept -> void
  {
    static_assert (mcs::serialization::has_nonintrusive_Implementation<Type>);
    static_assert
      ( !std::is_constructible_v<Type, mcs::serialization::IArchive&>
      );
    static_assert
      ( !requires
        ( Type const& value
        , mcs::serialization::OArchive& archive
        )
        {
          value.save (archive);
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

  template<typename Exception>
    auto require_service_error (Exception const& expected) -> void
  {
    require_nonintrusive_serialization<Exception>();

    using ServiceError = mcs::tiered_storage::service::Error;

    static_assert
      ( !requires
        {
          Exception::name;
        }
      );

    static_assert (std::is_base_of_v<ServiceError, Exception>);
    static_assert (std::is_base_of_v<mcs::Error, ServiceError>);
    static_assert (!std::is_constructible_v<ServiceError, std::string>);
    static_assert (!std::is_base_of_v<ServiceError, std::bad_alloc>);
    static_assert (!std::is_base_of_v<ServiceError, std::system_error>);

    mcs::testing::require_exception
      ( [&]
        {
          throw expected;
        }
      , mcs::testing::Assert<ServiceError>
        { [&] (ServiceError const& caught)
          {
            EXPECT_EQ (typeid (caught), typeid (Exception));
            EXPECT_STREQ (caught.what(), expected.what());
            auto const concrete {dynamic_cast<Exception const*> (&caught)};
            ASSERT_NE (concrete, nullptr) << caught.what();

            if constexpr (requires { expected.path(); })
            {
              EXPECT_EQ (concrete->path(), expected.path());
            }

            if constexpr (requires { expected.location(); })
            {
              EXPECT_EQ (concrete->location(), expected.location());
            }
          }
        }
      );
  }

  template<typename Type>
    [[nodiscard]] auto round_trip (Type const& value) -> Type
  {
    require_nonintrusive_serialization<Type>();

    auto const output {mcs::serialization::OArchive {value}};

    auto const bytes {output.bytes()};
    auto input {mcs::serialization::IArchive {bytes}};

    return mcs::serialization::load<Type> (input);
  }

  template<typename Type, typename... Fields>
    [[nodiscard]] auto deserialize_fields (Fields&&... fields) -> Type
  {
    auto const output
      { mcs::serialization::OArchive {std::forward<Fields> (fields)...}
      };

    auto const bytes {output.bytes()};
    auto input {mcs::serialization::IArchive {bytes}};

    return mcs::serialization::load<Type> (input);
  }

  template<typename Expected>
    [[nodiscard]] auto holds (Result const& result) -> bool
  {
    return result.visit
      ( [] (auto const& value) noexcept
        {
          return std::is_same_v
            < Expected
            , std::decay_t<decltype (value)>
            >;
        }
      );
  }

  TEST (TieredStorageArtifactValue, outcome_visits_held_value)
  {
    EXPECT_TRUE
      ( holds<mcs::tiered_storage::service::result::Unknown>
          ( ResultFactory::make_unknown()
          )
      );
    EXPECT_FALSE
      ( holds<mcs::tiered_storage::service::result::TimedOut>
          ( ResultFactory::make_unknown()
          )
      );
  }

  TEST (TieredStorageArtifactValue, result_formats_human_readably)
  {
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::State;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::artifact::state::ExportFailed;
    auto const status
      { ResultFactory::make
        ( ResultFactory::make_status
          ( artifact_path ("artifact")
          , Persistence {Persistent{}}
          , StateFactory::make (ExportFailed {"copy failed"})
          )
        )
      };

    EXPECT_EQ
      ( fmt::format ("{}", status)
      , "status persistence=persistent, state=export_failed"
      );
  }

  TEST (TieredStorageArtifactValue, results_provide_domain_operations)
  {
    auto const first {absolute_location ("/first")};
    auto const second {absolute_location ("/second")};
    auto results {ResultFactory::make_results()};

    ResultFactory::add (results, first, ResultFactory::make_unknown());
    ResultFactory::add (results, first, ResultFactory::make_timed_out());
    ResultFactory::add (results, second, ResultFactory::make_timed_out());

    EXPECT_EQ (results.size(), 2UL);
    EXPECT_TRUE
      ( holds<mcs::tiered_storage::service::result::Unknown>
          ( results.at (first)
          )
      );

    auto visited {std::size_t {0UL}};

    results.for_each
      ( [&] (Path const&, Result const&) noexcept
        {
          ++visited;
        }
      );

    EXPECT_EQ (visited, results.size());
  }

  TEST (TieredStorageArtifactValue, empty_results_succeed)
  {
    auto const results {ResultFactory::make_results()};

    EXPECT_TRUE (results.success());
  }

  TEST (TieredStorageArtifactValue, every_status_state_succeeds)
  {
    namespace state = mcs::tiered_storage::artifact::state;
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::State;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    auto const states
      { std::array
        { StateFactory::make (state::LocalTemporary{})
        , StateFactory::make (state::LocalDirty{})
        , StateFactory::make (state::Copying{})
        , StateFactory::make (state::LocalAndBacking{})
        , StateFactory::make (state::Released{})
        , StateFactory::make (state::ExportFailed {"failed"})
        , StateFactory::make (state::BackingOnly{})
        }
      };

    std::ranges::for_each
      ( states
      , [] (State const& state)
        {
          auto results {ResultFactory::make_results()};

          ResultFactory::add
            ( results
            , absolute_location ("/first")
            , ResultFactory::make
              ( ResultFactory::make_status
                ( artifact_path ("first")
                , Persistence {Persistent{}}
                , state
                )
              )
            );

          EXPECT_TRUE (results.success());

          ResultFactory::add
            ( results
            , absolute_location ("/second")
            , ResultFactory::make
              ( ResultFactory::make_status
                ( artifact_path ("second")
                , Persistence {Persistent{}}
                , state
                )
              )
            );

          EXPECT_TRUE (results.success());
        }
      );
  }

  TEST (TieredStorageArtifactValue, any_non_status_outcome_fails)
  {
    using mcs::tiered_storage::artifact::Persistence;
    using mcs::tiered_storage::artifact::Path;
    using mcs::tiered_storage::artifact::State;
    using mcs::tiered_storage::artifact::persistence::Persistent;
    using mcs::tiered_storage::artifact::state::LocalDirty;
    auto const outcomes
      { std::array
        { ResultFactory::make_unknown()
        , ResultFactory::make_timed_out()
        }
      };

    std::ranges::for_each
      ( outcomes
      , [] (Result const& outcome)
        {
          auto results {ResultFactory::make_results()};
          ResultFactory::add (results, absolute_location ("/first"), outcome);

          EXPECT_FALSE (results.success());

          ResultFactory::add
            ( results
            , absolute_location ("/second")
            , ResultFactory::make
              ( ResultFactory::make_status
                ( artifact_path ("second")
                , Persistence {Persistent{}}
                , StateFactory::make (LocalDirty{})
                )
              )
            );

          EXPECT_FALSE (results.success());
        }
      );
  }

  TEST (TieredStorageArtifactValue, result_construction_rejects_variants)
  {
    namespace error = mcs::tiered_storage::service::error;
    namespace result = mcs::tiered_storage::service::result;
    namespace artifact = mcs::tiered_storage::artifact;

    static_assert (std::is_default_constructible_v<Results>);
    static_assert (!std::is_constructible_v<Result, result::Status>);
    static_assert (!std::is_constructible_v<Result, result::Unknown>);
    static_assert (!std::is_constructible_v<Result, result::Invalid>);
    static_assert (!std::is_constructible_v<Result, result::Conflict>);
    static_assert (!std::is_constructible_v<Result, result::Unavailable>);
    static_assert (!std::is_constructible_v<Result, result::TimedOut>);
    static_assert (!std::is_constructible_v<Result, result::Failed>);
    static_assert (!std::is_aggregate_v<result::Status>);
    static_assert
      ( !std::is_constructible_v
        < result::Status
        , Path
        , artifact::Persistence
        , artifact::State
        >
      );
    static_assert (!std::is_default_constructible_v<result::Unknown>);
    static_assert (!std::is_default_constructible_v<result::TimedOut>);
    static_assert
      ( !std::is_constructible_v
        < result::Conflict
        , error::conflict::Artifact
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Conflict
        , error::conflict::Exists
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Invalid
        , error::invalid::Validation
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Invalid
        , error::invalid::Argument
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Unavailable
        , error::unavailable::Artifact
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Unavailable
        , error::unavailable::Persistence
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Unavailable
        , error::unavailable::Transition
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Unavailable
        , error::unavailable::Backing
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Unavailable
        , error::unavailable::Aborted
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Unavailable
        , error::unavailable::Closed
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Failed
        , error::failed::io::Read
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Failed
        , error::failed::io::Write
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Failed
        , error::failed::io::Close
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Failed
        , error::failed::io::Remove
        >
      );
    static_assert
      ( !std::is_constructible_v<result::Failed, error::failed::Export>
      );
    static_assert
      ( !std::is_constructible_v
        < result::Failed
        , error::failed::Unexpected
        >
      );
    static_assert
      ( std::is_same_v
        < decltype (std::declval<result::Status const&>().path())
        , Path const&
        >
      );
    static_assert
      ( std::is_same_v
        < decltype (std::declval<result::Status const&>().persistence())
        , artifact::Persistence const&
        >
      );
    static_assert
      ( std::is_same_v
        < decltype (std::declval<result::Status const&>().state())
        , artifact::State const&
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Conflict
        , std::variant<error::conflict::Artifact, error::conflict::Exists>
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Invalid
        , std::variant<error::invalid::Validation, error::invalid::Argument>
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Failed
        , std::variant
          < error::failed::io::Read
          , error::failed::io::Write
          , error::failed::io::Close
          , error::failed::io::Remove
          , error::failed::Export
          , error::failed::Unexpected
          >
        >
      );
    static_assert
      ( !std::is_constructible_v
        < result::Unavailable
        , std::variant
          < error::unavailable::Artifact
          , error::unavailable::Persistence
          , error::unavailable::Transition
          , error::unavailable::Backing
          , error::unavailable::Aborted
          , error::unavailable::Closed
          >
        >
      );
  }

  TEST (TieredStorageArtifactValue, state_construction_is_private)
  {
    namespace state = mcs::tiered_storage::artifact::state;
    using mcs::tiered_storage::artifact::State;

    static_assert (!std::is_constructible_v<State, state::LocalTemporary>);
    static_assert (!std::is_constructible_v<State, state::LocalDirty>);
    static_assert (!std::is_constructible_v<State, state::Copying>);
    static_assert (!std::is_constructible_v<State, state::LocalAndBacking>);
    static_assert (!std::is_constructible_v<State, state::Released>);
    static_assert (!std::is_constructible_v<State, state::ExportFailed>);
    static_assert (!std::is_constructible_v<State, state::BackingOnly>);
  }

  TEST (TieredStorageArtifactValue, error_construction_is_private)
  {
    namespace error = mcs::tiered_storage::service::error;
    namespace batch_error = mcs::tiered_storage::service::batch::error;
    namespace artifact = mcs::tiered_storage::artifact;
    namespace result = mcs::tiered_storage::service::result;
    namespace diagnostic = error::diagnostic;
    namespace validation = error::invalid::validation;

    static_assert (!std::is_constructible_v<error::Diagnostic, std::string>);
    static_assert
      ( !std::is_constructible_v<error::Diagnostic, std::exception_ptr>
      );
    static_assert
      ( !std::is_constructible_v<error::Diagnostic, diagnostic::Text>
      );
    static_assert
      ( !std::is_constructible_v<error::Diagnostic, diagnostic::Code>
      );
    static_assert (!std::is_constructible_v<diagnostic::Text, std::string>);
    static_assert
      ( !std::is_constructible_v
        < diagnostic::Code
        , std::string
        , diagnostic::Native
        >
      );
    static_assert
      ( !std::is_constructible_v
        < diagnostic::Native
        , std::string
        , int
        >
      );
    static_assert
      ( !std::is_constructible_v
        < validation::Violation
        , validation::Symlink
        >
      );
    static_assert
      ( !std::is_constructible_v
        < validation::Violation
        , validation::File
        >
      );
    static_assert
      ( !std::is_constructible_v
        < validation::Violation
        , validation::Links
        >
      );
    static_assert (!std::is_default_constructible_v<validation::Symlink>);
    static_assert
      ( !std::is_constructible_v
        < validation::File
        , std::optional<unsigned int>
        >
      );
    static_assert
      ( !std::is_constructible_v<validation::Links, unsigned long>
      );

    static_assert (!std::is_constructible_v<error::Diagnostic, std::string>);
    static_assert
      ( !std::is_constructible_v<error::Diagnostic, std::exception_ptr>
      );
    static_assert (!std::is_constructible_v<diagnostic::Text, std::string>);
    static_assert
      ( !std::is_constructible_v
        < diagnostic::Code
        , std::string
        , diagnostic::Native
        >
      );
    static_assert
      ( !std::is_constructible_v<diagnostic::Native, std::string, int>
      );
    static_assert
      ( !std::is_constructible_v
        < validation::File
        , std::optional<unsigned int>
        >
      );
    static_assert
      ( !std::is_constructible_v<validation::Links, unsigned long>
      );
    static_assert (!std::is_default_constructible_v<validation::Symlink>);
    static_assert
      ( !std::is_constructible_v
        < validation::Violation
        , validation::Symlink
        >
      );
    static_assert
      ( !std::is_constructible_v
        < validation::Violation
        , validation::File
        >
      );
    static_assert
      ( !std::is_constructible_v
        < validation::Violation
        , validation::Links
        >
      );

    static_assert
      ( !std::is_constructible_v
        < error::conflict::Exists
        , Path
        , std::filesystem::path
        >
      );
    static_assert
      ( !std::is_constructible_v<error::invalid::Argument, Path, std::string>
      );
    static_assert
      ( !std::is_constructible_v
        < error::invalid::Validation
        , Path
        , std::filesystem::path
        , error::invalid::validation::Violation
        >
      );
    static_assert (!std::is_constructible_v<error::failed::Export, Path>);
    static_assert
      ( !std::is_constructible_v<error::failed::Unexpected, error::Diagnostic>
      );
    static_assert
      ( !std::is_constructible_v
        < error::failed::io::Read
        , Path
        , std::filesystem::path
        , error::Diagnostic
        >
      );
    static_assert
      ( !std::is_constructible_v
        < error::failed::io::Write
        , Path
        , std::filesystem::path
        , error::Diagnostic
        >
      );
    static_assert
      ( !std::is_constructible_v
        < error::failed::io::Close
        , Path
        , std::filesystem::path
        , error::Diagnostic
        >
      );
    static_assert
      ( !std::is_constructible_v
        < error::failed::io::Remove
        , Path
        , std::filesystem::path
        , error::Diagnostic
        >
      );
    static_assert
      ( !std::is_constructible_v
        < error::failed::Unbacked
        , std::vector<Path>
        >
      );
    static_assert
      ( !std::is_constructible_v
        < error::unavailable::Artifact
        , Path
        , std::optional<result::Status>
        >
      );
    static_assert
      ( !std::is_constructible_v
        < error::unavailable::Backing
        , Path
        , result::Status
        >
      );
    static_assert
      ( !std::is_constructible_v
        < error::unavailable::Persistence
        , Path
        , artifact::Persistence
        , artifact::Persistence
        >
      );
    static_assert
      ( !std::is_constructible_v
        < error::unavailable::Transition
        , Path
        , result::Status
        , artifact::State
        >
      );
    static_assert
      ( !std::is_default_constructible_v<error::unavailable::Aborted>
      );
    static_assert
      ( !std::is_default_constructible_v<error::unavailable::Closed>
      );
    static_assert
      ( !std::is_constructible_v<error::unavailable::Unknown, Path>
      );
    static_assert
      ( !std::is_default_constructible_v<batch_error::MustNotBeEmpty>
      );
    static_assert
      ( !std::is_default_constructible_v
        < batch_error::MustNotContainDuplicates
        >
      );
  }

  TEST (TieredStorageArtifactValue, io_error_preserves_archive_field_order)
  {
    namespace artifact = mcs::tiered_storage::artifact;
    namespace error = mcs::tiered_storage::service::error;

    auto const path {absolute_location ("/artifact-value-test/data")};
    auto const location {std::filesystem::path {"/source/data"}};
    auto const error_code {std::make_error_code (std::errc::io_error)};
    auto const native
      { deserialize_fields<error::diagnostic::Native>
        ( std::string {"generic"}
        , error_code.value()
        )
      };
    auto const diagnostic
      { deserialize_fields<error::Diagnostic>
        ( std::string {"read failed"}
        , std::optional<error::diagnostic::Native> {native}
        )
      };
    auto const fields
      { mcs::serialization::OArchive {path, location, diagnostic}
      };
    auto const field_bytes {fields.bytes()};
    auto input {mcs::serialization::IArchive {field_bytes}};
    auto const restored
      { mcs::serialization::load<error::failed::io::Read> (input)
      };

    EXPECT_EQ (restored.path(), path);
    EXPECT_EQ (restored.location(), location);
    EXPECT_EQ (restored.diagnostic().message(), diagnostic.message());

    auto const output {mcs::serialization::OArchive {restored}};
    auto const output_bytes {output.bytes()};
    auto encoded {mcs::serialization::IArchive {output_bytes}};
    auto const saved_path
      { mcs::serialization::load<artifact::Path> (encoded)
      };
    auto const saved_location
      { mcs::serialization::load<std::filesystem::path> (encoded)
      };
    auto const saved_diagnostic
      { mcs::serialization::load<error::Diagnostic> (encoded)
      };

    EXPECT_EQ (saved_path, path);
    EXPECT_EQ (saved_location, location);
    EXPECT_EQ (saved_diagnostic.message(), diagnostic.message());

    auto const saved_code
      { get_if<error::diagnostic::Code> (saved_diagnostic)
      };

    ASSERT_NE (saved_code, nullptr) << saved_diagnostic.message();
    EXPECT_EQ (saved_code->native().category(), "generic");
    EXPECT_EQ
      ( saved_code->native().value()
      , std::make_error_code (std::errc::io_error).value()
      );
  }

  TEST (TieredStorageArtifactValue, unknown_artifact_error_round_trips)
  {
    namespace error = mcs::tiered_storage::service::error;

    auto const path {absolute_location ("/artifact-value-test/missing")};
    auto const bytes {mcs::serialization::OArchive {path}.bytes()};
    auto archive {mcs::serialization::IArchive {bytes}};
    auto const original
      { mcs::serialization::load<error::unavailable::Unknown> (archive)
      };
    auto const restored {round_trip (original)};

    require_service_error (restored);

    EXPECT_EQ (restored.path(), original.path());
    EXPECT_STREQ (restored.what(), original.what());
  }

  TEST (TieredStorageArtifactValue, diagnostic_alternatives_round_trip)
  {
    namespace diagnostic = mcs::tiered_storage::service::error::diagnostic;

    auto const text
      { deserialize_fields<diagnostic::Text>
          ( std::string {"text-only failure"}
          )
      };
    auto const coded
      { deserialize_fields<diagnostic::Code>
        ( std::string {"coded failure"}
        , std::string {"generic"}
        , 5
        )
      };

    static_assert (!std::is_constructible_v<diagnostic::Code, std::string>);
    static_assert
      ( std::is_same_v<decltype (text.message()), std::string const&>
      );
    static_assert
      ( std::is_same_v<decltype (coded.message()), std::string const&>
      );
    static_assert
      ( std::is_same_v<decltype (coded.native()), diagnostic::Native const&>
      );
    static_assert (noexcept (text.message()));
    static_assert (noexcept (coded.message()));
    static_assert (noexcept (coded.native()));

    auto const restored_text {round_trip (text)};
    auto const restored_code {round_trip (coded)};

    EXPECT_EQ (restored_text.message(), "text-only failure");
    EXPECT_EQ (restored_code.message(), "coded failure");
    EXPECT_EQ (restored_code.native().category(), "generic");
    EXPECT_EQ (restored_code.native().value(), 5);
  }

  TEST (TieredStorageArtifactValue, diagnostic_preserves_legacy_wire_format)
  {
    namespace error = mcs::tiered_storage::service::error;

    struct LegacyDiagnostic
    {
      std::string message;
      std::optional<error::diagnostic::Native> native;
    };

    auto const cases
      { std::array
        { LegacyDiagnostic
          { .message = "text-only failure"
          , .native = std::nullopt
          }
        , LegacyDiagnostic
          { .message = "coded failure"
          , .native
            = deserialize_fields<error::diagnostic::Native>
              ( std::string {"generic"}
              , 5
              )
          }
        }
      };

    for (auto const& original : cases)
    {
      SCOPED_TRACE (original.message);

      auto const legacy
        { mcs::serialization::OArchive
          { original.message
          , original.native
          }
        };

      auto const legacy_bytes {legacy.bytes()};
      auto input {mcs::serialization::IArchive {legacy_bytes}};

      auto const restored
        { mcs::serialization::load<error::Diagnostic> (input)
        };

      EXPECT_EQ (restored.message(), original.message);

      auto const code {get_if<error::diagnostic::Code> (restored)};

      EXPECT_EQ
        ( code != nullptr
        , original.native.has_value()
        ) << restored.message()
        ;

      if (!original.native)
      {
        EXPECT_NE
          ( get_if<error::diagnostic::Text> (restored)
          , nullptr
          ) << restored.message()
          ;
      }

      auto const encoded {mcs::serialization::OArchive {restored}};

      auto const encoded_bytes {encoded.bytes()};
      auto output {mcs::serialization::IArchive {encoded_bytes}};
      auto const message {mcs::serialization::load<std::string> (output)};
      auto const native
        { mcs::serialization::load
            < std::optional<error::diagnostic::Native>
            > (output)
        };

      EXPECT_EQ (message, original.message);
      ASSERT_EQ (native.has_value(), original.native.has_value());

      if (original.native)
      {
        ASSERT_TRUE (native.has_value());
        ASSERT_NE (code, nullptr) << restored.message();
        EXPECT_EQ (code->native().category(), original.native->category());
        EXPECT_EQ (code->native().value(), original.native->value());

        if (native.has_value())
        {
          EXPECT_EQ (native->category(), original.native->category());
          EXPECT_EQ (native->value(), original.native->value());
        }
      }
    }
  }

  TEST (TieredStorageArtifactValue, native_observers_preserve_context)
  {
    using mcs::tiered_storage::service::error::diagnostic::Native;

    auto const code {std::make_error_code (std::errc::io_error)};
    auto const native
      { deserialize_fields<Native>
        ( std::string {code.category().name()}
        , code.value()
        )
      };

    static_assert
      ( std::is_same_v<decltype (native.category()), std::string const&>
      );
    static_assert (std::is_same_v<decltype (native.value()), int>);
    static_assert (noexcept (native.category()));
    static_assert (noexcept (native.value()));

    EXPECT_EQ (native.category(), code.category().name());
    EXPECT_EQ (native.value(), code.value());

    auto const restored {round_trip (native)};

    EXPECT_EQ (restored.category(), native.category());
    EXPECT_EQ (restored.value(), native.value());
  }

  TEST (TieredStorageArtifactValue, validation_observers_preserve_context)
  {
    namespace validation
      = mcs::tiered_storage::service::error::invalid::validation
      ;

    static_assert
      ( !std::is_constructible_v
        < validation::Violation
        , std::variant
          < validation::Symlink
          , validation::File
          , validation::Links
          , validation::FileTypeMismatch
          >
        >
      );

    auto const file
      { deserialize_fields<validation::File>
          ( std::optional<unsigned int> {16877U}
          )
      };
    auto const links {deserialize_fields<validation::Links> (3UL)};

    static_assert
      ( std::is_same_v
        < decltype (file.mode())
        , std::optional<unsigned int> const&
        >
      );
    static_assert (std::is_same_v<decltype (links.count()), unsigned long>);
    static_assert (noexcept (file.mode()));
    static_assert (noexcept (links.count()));

    EXPECT_EQ (file.mode(), std::optional<unsigned int> {16877U});
    EXPECT_EQ (links.count(), 3UL);

    auto const restored_file {round_trip (file)};
    auto const restored_links {round_trip (links)};

    EXPECT_EQ (restored_file.mode(), file.mode());
    EXPECT_EQ (restored_links.count(), links.count());

    auto const missing
      { deserialize_fields<validation::File> (std::optional<unsigned int>{})
      };
    auto const restored_missing {round_trip (missing)};

    EXPECT_FALSE (missing.mode());
    EXPECT_FALSE (restored_missing.mode());
  }

  TEST (TieredStorageArtifactValue, diagnostic_observers_preserve_text)
  {
    namespace error = mcs::tiered_storage::service::error;

    auto const diagnostic
      { deserialize_fields<error::Diagnostic>
        ( std::string {"underlying failure"}
        , std::optional<error::diagnostic::Native>{}
        )
      };

    static_assert
      ( std::is_same_v<decltype (diagnostic.message()), std::string const&>
      );
    static_assert (noexcept (diagnostic.message()));

    auto const read_message
      { [] (auto const& value) noexcept -> std::string const&
        {
          return value.message();
        }
      };

    static_assert
      ( std::is_same_v
        < decltype (diagnostic.visit (read_message))
        , std::string const&
        >
      );

    EXPECT_EQ (&diagnostic.visit (read_message), &diagnostic.message());
    EXPECT_EQ (diagnostic.message(), "underlying failure");
    EXPECT_NE (get_if<error::diagnostic::Text> (diagnostic), nullptr);
    EXPECT_EQ (get_if<error::diagnostic::Code> (diagnostic), nullptr);

    auto const restored {round_trip (diagnostic)};

    EXPECT_EQ (restored.message(), diagnostic.message());
    EXPECT_NE (get_if<error::diagnostic::Text> (restored), nullptr);
    EXPECT_EQ (get_if<error::diagnostic::Code> (restored), nullptr);
  }

  TEST (TieredStorageArtifactValue, diagnostic_assignment_preserves_message)
  {
    namespace error = mcs::tiered_storage::service::error;

    auto const text
      { deserialize_fields<error::Diagnostic>
        ( std::string {"text-only failure"}
        , std::optional<error::diagnostic::Native>{}
        )
      };
    auto const native
      { deserialize_fields<error::diagnostic::Native>
        ( std::string {"generic"}
        , 5
        )
      };
    auto const coded
      { deserialize_fields<error::Diagnostic>
        ( std::string {"coded failure"}
        , std::optional<error::diagnostic::Native> {native}
        )
      };

    auto assigned {text};

    assigned = coded;
    EXPECT_EQ (assigned.message(), coded.message());

    assigned = text;
    EXPECT_EQ (assigned.message(), text.message());

    auto moving_code {coded};
    assigned = std::move (moving_code);

    EXPECT_EQ (assigned.message(), coded.message());

    auto moving_text {text};
    assigned = std::move (moving_text);
    EXPECT_EQ (assigned.message(), text.message());
  }
}
