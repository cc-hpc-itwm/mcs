// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Diagnostic.hpp>
#include <mcs/tiered_storage/service/error/Failed.hpp>
#include <string>

namespace mcs::tiered_storage::service::error::failed
{
  struct IO : public error::Artifact<Failed>
  {
    [[nodiscard]] auto location
      (
      ) const noexcept -> std::filesystem::path const&
      ;
    [[nodiscard]] auto diagnostic() const noexcept -> Diagnostic const&;

  protected:
    IO (std::string, artifact::Path, std::filesystem::path, Diagnostic);

  private:
    std::filesystem::path _location;
    Diagnostic _diagnostic;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::failed::IO>
  {
    using Type = tiered_storage::service::error::failed::IO;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
  };
}
