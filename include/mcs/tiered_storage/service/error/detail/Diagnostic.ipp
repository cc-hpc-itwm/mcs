// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <utility>
#include <variant>

namespace mcs::tiered_storage::service::error
{
  template<typename Visitor>
    requires ( util::is_visitor
               < Visitor
               , diagnostic::Text const&
               , diagnostic::Code const&
               >
             )
    auto Diagnostic::visit (Visitor&& visitor) const -> decltype(auto)
  {
    return std::visit (std::forward<Visitor> (visitor), _value);
  }
}
