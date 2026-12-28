// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <filesystem>
#include <fmt/base.h>
#include <mcs/util/AbsolutePath.hpp>

namespace mcs::tiered_storage::configuration
{
  struct Mountpoint
  {
    [[nodiscard]] Mountpoint (util::AbsolutePath);

    [[nodiscard]] auto path() const -> std::filesystem::path;

  private:
    util::AbsolutePath _path;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::configuration::Mountpoint>
  {
    template<typename ParseContext>
      constexpr auto parse (ParseContext&);

    template<typename FormatContext>
      auto format
        ( mcs::tiered_storage::configuration::Mountpoint const&
        , FormatContext& context
        ) const -> decltype (context.out());
  };
}

#include "detail/Mountpoint.ipp"
