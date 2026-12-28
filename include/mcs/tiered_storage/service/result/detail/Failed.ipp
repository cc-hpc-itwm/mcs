// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <utility>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  template<typename Visitor>
    requires ( util::is_visitor
               < Visitor
               , error::failed::io::Read const&
               , error::failed::io::Write const&
               , error::failed::io::Close const&
               , error::failed::io::Remove const&
               , error::failed::Export const&
               , error::failed::Unexpected const&
               >
             )
    auto Failed::visit (Visitor&& visitor) const -> decltype(auto)
  {
    return std::visit (std::forward<Visitor> (visitor), _cause);
  }
}
