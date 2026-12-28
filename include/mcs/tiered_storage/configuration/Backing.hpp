// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <fmt/base.h>
#include <mcs/util/AbsolutePath.hpp>

namespace mcs::tiered_storage::configuration
{
  struct Backing
  {
    [[nodiscard]] Backing (util::AbsolutePath);

    [[nodiscard]] auto path() const -> std::filesystem::path;

  private:
    util::AbsolutePath _path;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::configuration::Backing>
  {
    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      auto format
        ( mcs::tiered_storage::configuration::Backing const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

#include "detail/Backing.ipp"
