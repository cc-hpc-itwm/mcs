// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fmt/format.h>
#include <fmt/ranges.h>
#include <mcs/tiered_storage/bin/control/FMT/Result.hpp>
#include <mcs/tiered_storage/bin/control/FMT/detail/escape_json.hpp>
#include <mcs/tiered_storage/bin/control/Options.hpp>
#include <mcs/tiered_storage/expected_file_type_name.hpp>
#include <mcs/util/overloaded.hpp>
#include <memory>
#include <optional>
#include <string>
#include <type_traits>
#include <vector>

namespace mcs::tiered_storage::bin::control
{
  namespace
  {
    [[nodiscard]] auto error_message
      ( artifact::State const& state
      ) -> std::string const*
    {
      return state.visit
        ( util::overloaded
          { [] (artifact::state::ExportFailed const& failed) noexcept
            {
              return std::addressof (failed.error);
            }
          , [] (auto const&) noexcept -> std::string const*
            {
              return nullptr;
            }
          }
        );
    }

    [[nodiscard]] auto json
      ( service::result::Status const& status
      ) -> std::string
    {
      auto const status_error {error_message (status.state())};

      auto const error
        { status_error
          ? fmt::format ("\"{}\"", FMT::detail::escape_json (*status_error))
          : std::string {"null"}
        };

      return fmt::format
        ( R"({{"path":"{}","persistence":"{}",)"
          R"("state":"{}","error":{}}})"
        , FMT::detail::escape_json (status.path().path().string())
        , status.persistence()
        , status.state()
        , error
        );
    }

    [[nodiscard]] auto quoted (std::string const& text) -> std::string
    {
      return fmt::format ("\"{}\"", FMT::detail::escape_json (text));
    }

    [[nodiscard]] auto json
      ( artifact::Persistence const& value
      ) -> std::string
    {
      return quoted (fmt::format ("{}", value));
    }

    [[nodiscard]] auto json (artifact::State const& value) -> std::string
    {
      auto const error {error_message (value)};

      return fmt::format
        ( R"({{"state":{},"error":{}}})"
        , quoted (fmt::format ("{}", value))
        , error ? quoted (*error) : "null"
        );
    }

    using service::error::invalid::validation::FileTypeMismatch;

    template<typename Error>
      [[nodiscard]] auto context_json (Error const& error) -> std::string
    {
      auto fields {std::vector<std::string>{}};

      auto const add
        { [&] (char const* name, std::string const& value)
          {
            fields.emplace_back (fmt::format ("\"{}\":{}", name, value));
          }
        };

      if constexpr (requires { error.path(); })
      {
        add ("artifact", quoted (error.path().path().string()));
      }

      if constexpr (requires { error.location(); })
      {
        if constexpr (requires { error.location().path(); })
        {
          add ("location", quoted (error.location().path().string()));
        }
        else
        {
          add ("location", quoted (error.location().string()));
        }
      }

      if constexpr (requires { error.existing(); })
      {
        if constexpr
          ( std::is_same_v
            < std::remove_cvref_t<decltype (error.existing())>
            , std::optional<service::result::Status>
            >
          )
        {
          add ( "existing"
              , error.existing() ? json (*error.existing()) : "null"
              );
        }
        else
        {
          add ("existing", json (error.existing()));
        }
      }

      if constexpr (requires { error.requested(); })
      {
        add ("requested", json (error.requested()));
      }

      if constexpr (requires { error.violation(); })
      {
        add ( "validation"
            , error.violation().visit
              ( util::overloaded
                { [] (service::error::invalid::validation::Symlink const&)
                  {
                    return std::string {R"({"type":"symlink"})"};
                  }
                , [] (service::error::invalid::validation::File const& value)
                  {
                    return fmt::format
                      ( R"({{"type":"not_regular_file","mode":{}}})"
                      , value.mode() ? std::to_string (*value.mode()) : "null"
                      );
                  }
                , [] (service::error::invalid::validation::Links const& value)
                  {
                    return fmt::format
                      ( R"({{"type":"hard_links","count":{}}})"
                      , value.count()
                      );
                  }
                , [] (FileTypeMismatch const& value)
                  {
                    return fmt::format
                      ( R"({{"type":"file_type_mismatch",)"
                        R"("expected":"{}","mode":{}}})"
                      , tiered_storage::detail::expected_file_type_name
                          (value.expected())
                      , value.mode()
                      );
                  }
                }
              )
            );
      }

      if constexpr (requires { error.diagnostic(); })
      {
        auto const& diagnostic {error.diagnostic()};

        add ("diagnostic", quoted (diagnostic.message()));
        add ( "native_error"
            , diagnostic.visit
              ( util::overloaded
                { [] (service::error::diagnostic::Text const&) -> std::string
                  {
                    return "null";
                  }
                , [&] (service::error::diagnostic::Code const& code)
                  {
                    return fmt::format
                      ( R"({{"category":{},"value":{}}})"
                      , quoted (code.native().category())
                      , code.native().value()
                      );
                  }
                }
              )
            );
      }

      return fmt::format ("{{{}}}", fmt::join (fields, ","));
    }

    template<typename Failure>
      [[nodiscard]] auto failure_json
        ( char const* category
        , Failure const& failure
        ) -> std::string
    {
      return failure.visit
        ( [&] (auto const& error)
          {
            return fmt::format
              ( R"({{{}:{{"type":{},"message":{},"context":{}}}}})"
              , quoted (category)
              , quoted (std::string {failure.type()})
              , quoted (error.what())
              , context_json (error)
              );
          }
        );
    }

    [[nodiscard]] auto json (service::Result const& outcome) -> std::string
    {
      return outcome.visit
        ( util::overloaded
          { [] (service::result::Status const& status)
            {
              return fmt::format
                ( R"({{"status":{}}})"
                , json (status)
                );
            }
          , [] (service::result::Unknown const&)
            {
              return fmt::format
                ( R"({{"unknown":{{}}}})"
                );
            }
          , [] (service::result::Invalid const& value)
            {
              return failure_json ("invalid", value);
            }
          , [] (service::result::Conflict const& value)
            {
              return failure_json ("conflict", value);
            }
          , [] (service::result::Unavailable const& value)
            {
              return failure_json ("unavailable", value);
            }
          , [] (service::result::TimedOut const&)
            {
              return fmt::format
                ( R"({{"timed_out":{{}}}})"
                );
            }
          , [] (service::result::Failed const& value)
            {
              return failure_json ("failed", value);
            }
          }
        );
    }
  }

  FMT::Result::Result
    ( service::Results const& results
    , Options const& options
    )
    : _results {results}
    , _output {options.output()}
  {}

  auto FMT::Result::outcome_json
    ( service::Result const& outcome
    ) -> std::string
  {
    return json (outcome);
  }
}
