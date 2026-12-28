// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <cstddef>
#include <mcs/serialization/Concepts.hpp>
#include <vector>

namespace mcs::rpc::ping
{
  struct Ping
  {
    explicit Ping (std::vector<std::byte>);
    explicit Ping (unsigned int message_size);

    using Response = std::vector<std::byte>;

    std::vector<std::byte> data;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<rpc::ping::Ping>
  {
    using Type = rpc::ping::Ping;

    static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}
