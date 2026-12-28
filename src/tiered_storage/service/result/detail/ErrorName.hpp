// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <string_view>

namespace mcs::tiered_storage::service::error::conflict
{
  struct Artifact;
  struct Exists;
}

namespace mcs::tiered_storage::service::error::failed
{
  struct Export;
  struct Unexpected;
}

namespace mcs::tiered_storage::service::error::failed::io
{
  struct Close;
  struct Read;
  struct Remove;
  struct Write;
}

namespace mcs::tiered_storage::service::error::invalid
{
  struct Argument;
  struct Validation;
}

namespace mcs::tiered_storage::service::error::unavailable
{
  struct Aborted;
  struct Artifact;
  struct Backing;
  struct Cancelled;
  struct Closed;
  struct Persistence;
  struct Transition;
  struct Unknown;
}

namespace mcs::tiered_storage::service::result::detail
{
  struct ErrorName
  {
    [[nodiscard]] auto operator()
      ( error::conflict::Artifact const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::conflict::Exists const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::failed::Export const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::failed::Unexpected const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::failed::io::Close const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::failed::io::Read const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::failed::io::Remove const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::failed::io::Write const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::invalid::Argument const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::invalid::Validation const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::unavailable::Aborted const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::unavailable::Artifact const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::unavailable::Backing const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::unavailable::Cancelled const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::unavailable::Closed const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::unavailable::Persistence const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::unavailable::Transition const&
      ) const noexcept -> std::string_view
      ;
    [[nodiscard]] auto operator()
      ( error::unavailable::Unknown const&
      ) const noexcept -> std::string_view
      ;
  };
}
