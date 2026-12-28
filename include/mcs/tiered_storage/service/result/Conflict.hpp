// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/conflict/Artifact.hpp>
#include <mcs/tiered_storage/service/error/conflict/Exists.hpp>
#include <mcs/util/is_visitor.hpp>
#include <string>
#include <string_view>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  struct Conflict
  {
  public:
    [[nodiscard]] auto reason() const -> std::string;
    [[nodiscard]] auto type() const -> std::string_view;

    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor
                 , error::conflict::Artifact const&
                 , error::conflict::Exists const&
                 >
               )
      auto visit (Visitor&&) const -> decltype(auto);

  private:
    explicit Conflict (error::conflict::Artifact);
    explicit Conflict (error::conflict::Exists);

    using Cause = std::variant
      < error::conflict::Artifact
      , error::conflict::Exists
      >;

    explicit Conflict (Cause);

    Cause _cause;

    friend struct service::detail::ResultFactory;
    friend struct serialization::Implementation<Conflict>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::result::Conflict>
  {
    using Type = tiered_storage::service::result::Conflict;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

#include "detail/Conflict.ipp"
