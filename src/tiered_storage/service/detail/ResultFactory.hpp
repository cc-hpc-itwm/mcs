// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/service/Results.hpp>
#include <mcs/tiered_storage/service/error/conflict/Artifact.hpp>
#include <mcs/tiered_storage/service/error/conflict/Exists.hpp>
#include <mcs/tiered_storage/service/error/failed/Export.hpp>
#include <mcs/tiered_storage/service/error/failed/Unexpected.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Close.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Read.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Remove.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Write.hpp>
#include <mcs/tiered_storage/service/error/invalid/Argument.hpp>
#include <mcs/tiered_storage/service/error/invalid/Validation.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Aborted.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Artifact.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Backing.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Cancelled.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Closed.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Persistence.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Transition.hpp>
#include <service/detail/ErrorFactory.hpp>
#include <utility>

namespace mcs::tiered_storage::service::detail
{
  struct ResultFactory
  {
    template<typename Error, typename... Arguments>
      [[nodiscard]] static auto make_error (Arguments&&... arguments) -> Result
    {
      return make
        ( ErrorFactory::make<Error> (std::forward<Arguments> (arguments)...)
        );
    }

    [[nodiscard]] static auto make_status
      ( artifact::Path
      , artifact::Persistence
      , artifact::State
      ) -> result::Status
      ;
    [[nodiscard]] static auto make (result::Status) -> Result;
    [[nodiscard]] static auto make (error::conflict::Artifact) -> Result;
    [[nodiscard]] static auto make (error::conflict::Exists) -> Result;
    [[nodiscard]] static auto make (error::failed::Export) -> Result;
    [[nodiscard]] static auto make (error::failed::Unexpected) -> Result;
    [[nodiscard]] static auto make (error::failed::io::Close) -> Result;
    [[nodiscard]] static auto make (error::failed::io::Read) -> Result;
    [[nodiscard]] static auto make (error::failed::io::Remove) -> Result;
    [[nodiscard]] static auto make (error::failed::io::Write) -> Result;
    [[nodiscard]] static auto make (error::invalid::Argument) -> Result;
    [[nodiscard]] static auto make (error::invalid::Validation) -> Result;
    [[nodiscard]] static auto make (error::unavailable::Aborted) -> Result;
    [[nodiscard]] static auto make (error::unavailable::Artifact) -> Result;
    [[nodiscard]] static auto make (error::unavailable::Backing) -> Result;
    [[nodiscard]] static auto make (error::unavailable::Cancelled) -> Result;
    [[nodiscard]] static auto make (error::unavailable::Closed) -> Result;
    [[nodiscard]] static auto make (error::unavailable::Persistence) -> Result;
    [[nodiscard]] static auto make (error::unavailable::Transition) -> Result;
    [[nodiscard]] static auto make_unknown() -> Result;
    [[nodiscard]] static auto make_timed_out() -> Result;

    [[nodiscard]] static auto make_results() -> Results;
    static auto add (Results&, artifact::Path, Result) -> void;
  };
}
