// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/artifact/Path.hpp>
#include <string>

namespace mcs::tiered_storage::service::error
{
  template<typename Category>
    struct Artifact : public Category
  {
    [[nodiscard]] auto path() const noexcept -> artifact::Path const&;

  protected:
    Artifact (artifact::Path, std::string);

  private:
    artifact::Path _path;
  };
}

#include "detail/Artifact.ipp"
