// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <compare>
#include <filesystem>
#include <functional>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/util/AbsolutePath.hpp>

namespace mcs::tiered_storage::artifact
{
  // Absolute UTF-8 filesystem path identifying an artifact.
  //
  struct Path
  {
    [[nodiscard]] explicit Path (util::AbsolutePath);

    [[nodiscard]] auto path() const -> std::filesystem::path;

    [[nodiscard]] auto operator<=> (Path const&) const noexcept = default;

  private:
    util::AbsolutePath _value;

    friend struct serialization::Implementation<Path>;
    friend struct std::hash<Path>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::artifact::Path>
  {
    using Type = tiered_storage::artifact::Path;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}

namespace std
{
  template<>
    struct hash<mcs::tiered_storage::artifact::Path>
  {
    [[nodiscard]] auto operator()
      ( mcs::tiered_storage::artifact::Path const&
      ) const noexcept -> size_t
      ;
  };
}
