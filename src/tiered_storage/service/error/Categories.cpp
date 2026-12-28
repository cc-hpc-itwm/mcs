// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/tiered_storage/service/Error.hpp>
#include <mcs/tiered_storage/service/error/Conflict.hpp>
#include <mcs/tiered_storage/service/error/Failed.hpp>
#include <mcs/tiered_storage/service/error/Invalid.hpp>
#include <mcs/tiered_storage/service/error/Unavailable.hpp>
#include <string>
#include <utility>

namespace mcs::tiered_storage::service
{
  Error::Error (std::string message)
    : tiered_storage::Error {std::move (message)}
  {}
}

namespace mcs::tiered_storage::service::error
{
  Invalid::Invalid (std::string message)
    : service::Error {std::move (message)}
  {}

  Conflict::Conflict (std::string message)
    : service::Error {std::move (message)}
  {}

  Unavailable::Unavailable (std::string message)
    : service::Error {std::move (message)}
  {}

  Failed::Failed (std::string message)
    : service::Error {std::move (message)}
  {}
}
