// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <mcs/tiered_storage/Configuration.hpp>
#include <mcs/tiered_storage/configuration/Backing.hpp>
#include <mcs/tiered_storage/configuration/Mountpoint.hpp>
#include <mcs/util/command_line/Parsed.hpp>

namespace mcs::tiered_storage::bin::provider
{
  [[nodiscard]] auto make_configuration
    ( configuration::Mountpoint
    , configuration::Backing
    , std::filesystem::path const&
    , util::command_line::Parsed const&
    ) -> Configuration
    ;
}
