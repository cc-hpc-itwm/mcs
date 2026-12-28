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
               , error::unavailable::Artifact const&
               , error::unavailable::Persistence const&
               , error::unavailable::Transition const&
               , error::unavailable::Backing const&
               , error::unavailable::Aborted const&
               , error::unavailable::Closed const&
               , error::unavailable::Cancelled const&
               >
             )
    auto Unavailable::visit (Visitor&& visitor) const -> decltype(auto)
  {
    return std::visit (std::forward<Visitor> (visitor), _cause);
  }
}
