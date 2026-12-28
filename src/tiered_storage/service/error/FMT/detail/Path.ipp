// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter
      < mcs::tiered_storage::service::error::FMT::Path
      >::parse
        ( ParseContext& context
        )
    {
      return context.begin();
    }

  template<typename FormatContext>
    auto formatter
      < mcs::tiered_storage::service::error::FMT::Path
      >::format
        ( Type const& value
        , FormatContext& context
        ) const -> decltype (context.out())
  {
    return fmt::format_to
      ( context.out()
      , "{}"
      , value._path.path().generic_string()
      );
  }
}
