// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/expected_file_type_name.hpp>
#include <mcs/util/overloaded.hpp>
#include <string_view>
#include <variant>

namespace mcs::tiered_storage::detail
{
  using FileTypeMismatch
    = service::error::invalid::validation::FileTypeMismatch
    ;

  auto expected_file_type_name
    ( FileTypeMismatch::Expected const& expected
    ) -> std::string_view
  {
    using service::error::invalid::validation::FileTypeMismatch;

    return std::visit
      ( util::overloaded
        { [] (FileTypeMismatch::RegularFile) noexcept
          {
            return "regular_file";
          }
        , [] (FileTypeMismatch::Directory) noexcept
          {
            return "directory";
          }
        }
      , expected
      );
  }
}
