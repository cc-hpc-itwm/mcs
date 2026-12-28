// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <filesystem>
#include <fmt/format.h>
#include <mcs/serialization/STD/filesystem/path.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/expected_file_type_name.hpp>
#include <mcs/tiered_storage/service/error/invalid/Validation.hpp>
#include <mcs/util/overloaded.hpp>
#include <service/error/FMT/Path.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service::error::invalid
{
  namespace
  {
    [[nodiscard]] auto validation_message
      ( validation::Violation const& violation
      ) -> std::string
    {
      return violation.visit
        ( util::overloaded
          { [] (validation::Symlink const&)
            {
              return std::string {"artifact path contains a symlink"};
            }
          , [] (validation::File const& value)
            {
              return value.mode()
                ? fmt::format
                  ( "artifact is not a regular file (mode={:#o})"
                  , *value.mode()
                  )
                : "artifact is not a regular file (missing)"
                ;
            }
          , [] (validation::Links const& value)
            {
              if (value.count() == 0UL)
              {
                return std::string
                  { "artifact no longer has a filesystem name"
                  };
              }

              return fmt::format
                ( "artifact must have exactly one hard link (actual={})"
                , value.count()
                );
            }
          , [] (validation::FileTypeMismatch const& value)
            {
              return fmt::format
                ( "artifact path type mismatch (expected={}, mode={:#o})"
                , tiered_storage::detail::expected_file_type_name
                    (value.expected())
                , value.mode()
                );
            }
          }
        );
    }
  }

  Validation::Validation
    ( artifact::Path path
    , std::filesystem::path location
    , error::invalid::validation::Violation violation
    )
      : error::Artifact<Invalid>
        { path
        , fmt::format
          ( "{}: artifact='{}', location='{}'"
          , validation_message (violation)
          , error::FMT::Path {path}
          , location.string()
          )
        }
      , _location {std::move (location)}
      , _violation {std::move (violation)}
  {}

  auto Validation::location() const noexcept -> std::filesystem::path const&
  {
    return _location;
  }

  auto Validation::violation
    (
    ) const noexcept -> error::invalid::validation::Violation const&
  {
    return _violation;
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::error::invalid::Validation>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.path());
    save (archive, value.location());

    return save (archive, value.violation());
  }

  auto Implementation<tiered_storage::service::error::invalid::Validation>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type
      { load<tiered_storage::artifact::Path> (archive)
      , load<std::filesystem::path> (archive)
      , load<tiered_storage::service::error::invalid::validation::Violation> (archive)
      };
  }
}
