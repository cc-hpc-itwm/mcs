// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/Artifact.hpp>
#include <mcs/tiered_storage/service/error/Invalid.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/Violation.hpp>

namespace mcs::tiered_storage::service::error::invalid
{
  struct Validation final : public error::Artifact<Invalid>
  {
    [[nodiscard]] auto location
      (
      ) const noexcept -> std::filesystem::path const&
      ;
    [[nodiscard]] auto violation
      (
      ) const noexcept -> validation::Violation const&
      ;

    ~Validation() override = default;
    Validation (Validation const&) = default;
    Validation (Validation&&) noexcept = default;
    auto operator= (Validation const&) -> Validation& = default;
    auto operator= (Validation&&) noexcept -> Validation& = default;

  private:
    Validation (artifact::Path, std::filesystem::path, validation::Violation);

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Validation>;

    std::filesystem::path _location;
    validation::Violation _violation;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::invalid::Validation
      >
  {
    using Type = tiered_storage::service::error::invalid::Validation;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
