// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include "ErrorName.hpp"
#include <string_view>

namespace mcs::tiered_storage::service::result::detail
{
  auto ErrorName::operator()
    ( error::conflict::Artifact const&
    ) const noexcept -> std::string_view
  {
    return "artifact_conflict";
  }

  auto ErrorName::operator()
    ( error::conflict::Exists const&
    ) const noexcept -> std::string_view
  {
    return "artifact_already_exists";
  }

  auto ErrorName::operator()
    ( error::failed::Export const&
    ) const noexcept -> std::string_view
  {
    return "artifact_export_failed";
  }

  auto ErrorName::operator()
    ( error::failed::Unexpected const&
    ) const noexcept -> std::string_view
  {
    return "unexpected";
  }

  auto ErrorName::operator()
    ( error::failed::io::Close const&
    ) const noexcept -> std::string_view
  {
    return "artifact_close_failed";
  }

  auto ErrorName::operator()
    ( error::failed::io::Read const&
    ) const noexcept -> std::string_view
  {
    return "artifact_read_failed";
  }

  auto ErrorName::operator()
    ( error::failed::io::Remove const&
    ) const noexcept -> std::string_view
  {
    return "artifact_removal_failed";
  }

  auto ErrorName::operator()
    ( error::failed::io::Write const&
    ) const noexcept -> std::string_view
  {
    return "artifact_write_failed";
  }

  auto ErrorName::operator()
    ( error::invalid::Argument const&
    ) const noexcept -> std::string_view
  {
    return "invalid_argument";
  }

  auto ErrorName::operator()
    ( error::invalid::Validation const&
    ) const noexcept -> std::string_view
  {
    return "artifact_validation_failed";
  }

  auto ErrorName::operator()
    ( error::unavailable::Aborted const&
    ) const noexcept -> std::string_view
  {
    return "service_aborted";
  }

  auto ErrorName::operator()
    ( error::unavailable::Artifact const&
    ) const noexcept -> std::string_view
  {
    return "artifact_unavailable";
  }

  auto ErrorName::operator()
    ( error::unavailable::Backing const&
    ) const noexcept -> std::string_view
  {
    return "artifact_not_backed";
  }

  auto ErrorName::operator()
    ( error::unavailable::Cancelled const&
    ) const noexcept -> std::string_view
  {
    return "wait_cancelled";
  }

  auto ErrorName::operator()
    ( error::unavailable::Closed const&
    ) const noexcept -> std::string_view
  {
    return "service_not_accepting_artifacts";
  }

  auto ErrorName::operator()
    ( error::unavailable::Persistence const&
    ) const noexcept -> std::string_view
  {
    return "artifact_persistence_mismatch";
  }

  auto ErrorName::operator()
    ( error::unavailable::Transition const&
    ) const noexcept -> std::string_view
  {
    return "invalid_artifact_transition";
  }

  auto ErrorName::operator()
    ( error::unavailable::Unknown const&
    ) const noexcept -> std::string_view
  {
    return "unknown_artifact";
  }
}
