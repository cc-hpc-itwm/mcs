// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/invalid/Argument.hpp>
#include <mcs/tiered_storage/service/error/invalid/Validation.hpp>
#include <mcs/util/is_visitor.hpp>
#include <string>
#include <string_view>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  struct Invalid
  {
  public:
    [[nodiscard]] auto reason() const -> std::string;
    [[nodiscard]] auto type() const -> std::string_view;

    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor
                 , error::invalid::Validation const&
                 , error::invalid::Argument const&
                 >
               )
      auto visit (Visitor&&) const -> decltype(auto);

  private:
    explicit Invalid (error::invalid::Validation);
    explicit Invalid (error::invalid::Argument);

    using Cause = std::variant
      < error::invalid::Validation
      , error::invalid::Argument
      >;

    explicit Invalid (Cause);

    Cause _cause;

    friend struct service::detail::ResultFactory;
    friend struct serialization::Implementation<Invalid>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::result::Invalid>
  {
    using Type = tiered_storage::service::result::Invalid;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

#include "detail/Invalid.ipp"
