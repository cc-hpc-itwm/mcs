// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <chrono>
#include <filesystem>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/bin/control/Output.hpp>
#include <mcs/tiered_storage/bin/option/ControlPath.hpp>
#include <mcs/tiered_storage/service/wait/CorrelationID.hpp>
#include <mcs/tiered_storage/service/wait/ID.hpp>
#include <mcs/util/command_line/Parsed.hpp>
#include <mcs/util/command_line/option/Flag.hpp>
#include <mcs/util/command_line/option/Parameter.hpp>
#include <unordered_map>
#include <unordered_set>

namespace mcs::tiered_storage::bin::control::option
{
  using util::command_line::option::Parameter;
  using Multiplicity = Parameter::Multiplicity;
  using Presence = Parameter::Presence;

  using bin::option::control_path;
  constexpr auto correlation_id
    { Parameter {"correlation-id", Presence::Optional{}}
    };
  constexpr auto output {Parameter {"output", Presence::Optional{}}};
  constexpr auto retry {util::command_line::option::Flag {"retry"}};
  constexpr auto path
    { Parameter
      { "path"
      , Presence::Required{}
      , Multiplicity::Repeatable{}
      }
    };
  constexpr auto path_persistence
    { Parameter
      { "path-persistence"
      , Presence::Required{}
      , Multiplicity::Repeatable{}
      }
    };
  constexpr auto timeout_milliseconds
    { Parameter {"timeout-milliseconds", Presence::Optional{}}
    };
  constexpr auto wait_id {Parameter {"wait-id"}};
}

namespace mcs::tiered_storage::bin::control
{
  [[nodiscard]] auto schema() -> util::command_line::Schema;

  // Domain conversions backed by parsed arguments. Input strings must
  // remain alive and unchanged while this object or any copy is used.
  //
  struct Options
  {
    [[nodiscard]] explicit Options (util::command_line::Parsed);

    [[nodiscard]] auto output() const noexcept -> Output const&;
    [[nodiscard]] auto socket_path() const -> std::filesystem::path;

    [[nodiscard]] auto artifacts
      (
      ) const -> std::unordered_map<artifact::Path, artifact::Persistence>
      ;
    [[nodiscard]] auto paths
      (
      ) const -> std::unordered_set<artifact::Path>
      ;
    [[nodiscard]] auto timeout() const -> std::chrono::milliseconds;
    [[nodiscard]] auto retry() const -> bool;
    [[nodiscard]] auto correlation_id
      (
      ) const -> service::wait::CorrelationID
      ;
    [[nodiscard]] auto wait_id() const -> service::wait::ID;

  private:
    util::command_line::Parsed _parsed;
    Output _output;
    std::filesystem::path _socket;
  };
}
