// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Failed.hpp>
#include <vector>

namespace mcs::tiered_storage::service::error::failed
{
  struct Unbacked : public Failed
  {
    [[nodiscard]] auto paths
      (
      ) const noexcept -> std::vector<artifact::Path> const&
      ;

    ~Unbacked() override = default;
    Unbacked (Unbacked const&) = default;
    Unbacked (Unbacked&&) noexcept = default;
    auto operator= (Unbacked const&) -> Unbacked& = default;
    auto operator= (Unbacked&&) noexcept -> Unbacked& = default;

  private:
    [[nodiscard]] explicit Unbacked (std::vector<artifact::Path>);

    friend struct service::detail::ErrorFactory;

    std::vector<artifact::Path> _paths;
  };
}
