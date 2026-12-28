// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/Error.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <string>

namespace mcs::tiered_storage::service
{
  // Service exception hierarchy. Names below Error are relative to
  // mcs::tiered_storage::service.
  //
  // tiered_storage::Error
  // `- Error
  //    +- error::Conflict
  //    |  `- error::Artifact<error::Conflict>
  //    |     +- error::conflict::Artifact
  //    |     `- error::conflict::Exists
  //    +- error::Failed
  //    |  +- error::Artifact<error::Failed>
  //    |  |  +- error::failed::Export
  //    |  |  `- error::failed::IO
  //    |  |     +- error::failed::io::Close
  //    |  |     +- error::failed::io::Read
  //    |  |     +- error::failed::io::Remove
  //    |  |     `- error::failed::io::Write
  //    |  +- error::failed::Unbacked
  //    |  `- error::failed::Unexpected
  //    +- error::Invalid
  //    |  +- error::Artifact<error::Invalid>
  //    |  |  `- error::invalid::Validation
  //    |  +- error::invalid::Argument
  //    |  +- batch::error::MustNotBeEmpty
  //    |  `- batch::error::MustNotContainDuplicates
  //    `- error::Unavailable
  //       +- error::Artifact<error::Unavailable>
  //       |  +- error::unavailable::Artifact
  //       |  +- error::unavailable::Backing
  //       |  +- error::unavailable::Persistence
  //       |  +- error::unavailable::Transition
  //       |  `- error::unavailable::Unknown
  //       +- error::unavailable::Aborted
  //       +- error::unavailable::Cancelled
  //       `- error::unavailable::Closed
  //
  // error::Artifact<Category> adds the artifact path to its category base.
  // error::Diagnostic, error::diagnostic::*, and
  // error::invalid::validation::* are context values, not derived errors.
  //
  struct Error : public tiered_storage::Error
  {
  protected:
    explicit Error (std::string);
  };
}
