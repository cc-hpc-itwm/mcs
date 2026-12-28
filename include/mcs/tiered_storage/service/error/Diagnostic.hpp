// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <exception>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Code.hpp>
#include <mcs/tiered_storage/service/error/diagnostic/Text.hpp>
#include <mcs/util/is_visitor.hpp>
#include <string>
#include <variant>

namespace mcs::tiered_storage::service::error
{
  struct Diagnostic
  {
  public:
    [[nodiscard]] auto message() const noexcept -> std::string const&;

    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor
                 , diagnostic::Text const&
                 , diagnostic::Code const&
                 >
               )
      auto visit (Visitor&&) const -> decltype(auto);

  private:
    explicit Diagnostic (std::string);
    explicit Diagnostic (std::exception_ptr);
    explicit Diagnostic (diagnostic::Text);
    explicit Diagnostic (diagnostic::Code);

    using Value = std::variant<diagnostic::Text, diagnostic::Code>;

    Value _value;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Diagnostic>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::error::Diagnostic>
  {
    using Type = tiered_storage::service::error::Diagnostic;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}

#include "detail/Diagnostic.ipp"
