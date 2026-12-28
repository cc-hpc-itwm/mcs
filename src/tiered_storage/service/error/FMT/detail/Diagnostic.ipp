// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <mcs/util/overloaded.hpp>

namespace fmt
{
  template<typename ParseContext>
    constexpr auto formatter
      < mcs::tiered_storage::service::error::FMT::Diagnostic
      >::parse
        ( ParseContext& context
        )
    {
      return context.begin();
    }

  template<typename FormatContext>
    auto formatter
      < mcs::tiered_storage::service::error::FMT::Diagnostic
      >::format
        ( Type const& value
        , FormatContext& context
        ) const -> decltype (context.out())
  {
    using Text = mcs::tiered_storage::service::error::diagnostic::Text;
    using Code = mcs::tiered_storage::service::error::diagnostic::Code;

    return value._diagnostic.visit
      ( mcs::util::overloaded
        { [&] (Text const& text)
          {
            return fmt::format_to (context.out(), "{}", text.message());
          }
        , [&] (Code const& code)
          {
            return fmt::format_to
              ( context.out()
              , "{} (native {}:{})"
              , code.message()
              , code.native().category()
              , code.native().value()
              );
          }
        }
      );
  }
}
