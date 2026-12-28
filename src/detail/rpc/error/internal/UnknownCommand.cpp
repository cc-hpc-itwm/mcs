// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/rpc/error/internal/UnknownCommand.hpp>

namespace mcs::rpc::error::internal
{
  UnknownCommand::UnknownCommand
    ()
      : mcs::Error {"Unknown command."}
  {}
  UnknownCommand::~UnknownCommand() = default;
}
