// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Aborted.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Artifact.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Backing.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Cancelled.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Closed.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Persistence.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Transition.hpp>
#include <mcs/util/is_visitor.hpp>
#include <string>
#include <string_view>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  struct Unavailable
  {
  public:
    [[nodiscard]] auto reason() const -> std::string;
    [[nodiscard]] auto type() const -> std::string_view;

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
      auto visit (Visitor&&) const -> decltype(auto);

  private:
    explicit Unavailable (error::unavailable::Artifact);
    explicit Unavailable (error::unavailable::Persistence);
    explicit Unavailable (error::unavailable::Transition);
    explicit Unavailable (error::unavailable::Backing);
    explicit Unavailable (error::unavailable::Aborted);
    explicit Unavailable (error::unavailable::Closed);
    explicit Unavailable (error::unavailable::Cancelled);

    using Cause = std::variant
      < error::unavailable::Artifact
      , error::unavailable::Persistence
      , error::unavailable::Transition
      , error::unavailable::Backing
      , error::unavailable::Aborted
      , error::unavailable::Closed
      , error::unavailable::Cancelled
      >;

    explicit Unavailable (Cause);

    Cause _cause;

    friend struct service::detail::ResultFactory;
    friend struct serialization::Implementation<Unavailable>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::result::Unavailable>
  {
    using Type = tiered_storage::service::result::Unavailable;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

#include "detail/Unavailable.ipp"
