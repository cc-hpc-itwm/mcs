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
               , error::invalid::Validation const&
               , error::invalid::Argument const&
               >
             )
    auto Invalid::visit (Visitor&& visitor) const -> decltype(auto)
  {
    return std::visit (std::forward<Visitor> (visitor), _cause);
  }
}
