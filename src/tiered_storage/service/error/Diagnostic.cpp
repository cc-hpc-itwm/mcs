// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <exception>
#include <fmt/format.h>
#include <mcs/serialization/STD/optional.hpp>
#include <mcs/serialization/STD/string.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/error/Diagnostic.hpp>
#include <mcs/util/FMT/STD/exception.hpp>
#include <mcs/util/overloaded.hpp>
#include <optional>
#include <service/detail/ErrorFactory.hpp>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::service::error
{
  using mcs::tiered_storage::service::detail::ErrorFactory;

  namespace
  {
    [[nodiscard]] auto native_error
      ( std::exception const& error
      ) -> std::optional<diagnostic::Native>
    {
      if (auto const system {dynamic_cast<std::system_error const*>(&error)})
      {
        return ErrorFactory::make<diagnostic::Native>
          ( system->code().category().name()
          , system->code().value()
          );
      }

      try
      {
        std::rethrow_if_nested (error);
      }
      catch (std::exception const& nested)
      {
        return native_error (nested);
      }
      catch (...)
      {
        return {};
      }

      return {};
    }

    [[nodiscard]] auto from_exception
      ( std::exception_ptr exception
      ) -> Diagnostic
    {
      auto message {fmt::format ("{}", exception)};

      try
      {
        std::rethrow_exception (exception);
      }
      catch (std::exception const& error)
      {
        if (auto native {native_error (error)})
        {
          return ErrorFactory::make<Diagnostic>
            ( ErrorFactory::make<diagnostic::Code>
              ( std::move (message)
              , std::move (*native)
              )
            );
        }
      }
      catch (...)
      {
        return ErrorFactory::make<Diagnostic>
          ( ErrorFactory::make<diagnostic::Text> (std::move (message))
          );
      }

      return ErrorFactory::make<Diagnostic>
        ( ErrorFactory::make<diagnostic::Text> (std::move (message))
        );
    }
  }

  Diagnostic::Diagnostic (std::string text)
    : Diagnostic {ErrorFactory::make<diagnostic::Text> (std::move (text))}
  {}

  Diagnostic::Diagnostic (std::exception_ptr exception)
    : Diagnostic {from_exception (std::move (exception))}
  {}

  Diagnostic::Diagnostic (diagnostic::Text text)
    : _value {std::move (text)}
  {}

  Diagnostic::Diagnostic (diagnostic::Code code)
    : _value {std::move (code)}
  {}

  auto Diagnostic::message() const noexcept -> std::string const&
  {
    // Nonthrowing moves keep an alternative active during assignment.
    //
    static_assert (std::is_nothrow_move_constructible_v<Value>);

    if (auto const text {std::get_if<diagnostic::Text> (&_value)})
    {
      return text->message();
    }

    return std::get_if<diagnostic::Code> (&_value)->message();
  }
}

namespace mcs::serialization
{
  using mcs::tiered_storage::service::detail::ErrorFactory;

  auto Implementation<tiered_storage::service::error::Diagnostic>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value.message());

    using Native = tiered_storage::service::error::diagnostic::Native;

    return value.visit
      ( util::overloaded
        { [&]
          ( tiered_storage::service::error::diagnostic::Text const&
          ) -> OArchive&
          {
            save (archive, std::optional<Native>{});

            return archive;
          }
        , [&]
          ( tiered_storage::service::error::diagnostic::Code const& code
          ) -> OArchive&
          {
            save (archive, std::optional<Native> {code.native()});

            return archive;
          }
        }
      );
  }

  auto Implementation<tiered_storage::service::error::Diagnostic>::input
    ( IArchive& archive
    ) -> Type
  {
    using Code = tiered_storage::service::error::diagnostic::Code;
    using Native = tiered_storage::service::error::diagnostic::Native;
    using Text = tiered_storage::service::error::diagnostic::Text;

    auto message {load<std::string> (archive)};

    if (auto native {load<std::optional<Native>> (archive)})
    {
      return Type
        { ErrorFactory::make<Code> (std::move (message), std::move (*native))
        };
    }

    return Type {ErrorFactory::make<Text> (std::move (message))};
  }
}
