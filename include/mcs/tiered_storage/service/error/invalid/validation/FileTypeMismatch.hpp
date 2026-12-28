// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <variant>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  struct FileTypeMismatch
  {
    struct RegularFile{};
    struct Directory{};
    using Expected = std::variant<RegularFile, Directory>;

    [[nodiscard]] auto expected() const noexcept -> Expected const&;
    [[nodiscard]] auto mode() const noexcept -> unsigned int;

  private:
    FileTypeMismatch (Expected, unsigned int mode);

    Expected _expected;
    unsigned int _mode;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<FileTypeMismatch>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::invalid::validation::FileTypeMismatch
      >
  {
    using Type
      = tiered_storage::service::error::invalid::validation::FileTypeMismatch
      ;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
