// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ErrorFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/File.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/FileTypeMismatch.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/Links.hpp>
#include <mcs/tiered_storage/service/error/invalid/validation/Symlink.hpp>
#include <mcs/util/is_visitor.hpp>
#include <variant>

namespace mcs::tiered_storage::service::error::invalid::validation
{
  struct Violation
  {
  public:
    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor
                 , Symlink const&
                 , File const&
                 , Links const&
                 , FileTypeMismatch const&
                 >
               )
      auto visit (Visitor&&) const -> decltype(auto);

  private:
    explicit Violation (Symlink);
    explicit Violation (File);
    explicit Violation (Links);
    explicit Violation (FileTypeMismatch);

    using Value = std::variant<Symlink, File, Links, FileTypeMismatch>;

    explicit Violation (Value);

    Value _violation;

    friend struct service::detail::ErrorFactory;
    friend struct serialization::Implementation<Violation>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation
      < tiered_storage::service::error::invalid::validation::Violation
      >
  {
    using Type
      = tiered_storage::service::error::invalid::validation::Violation;

    [[nodiscard]] static auto output (OArchive&, Type const&) -> OArchive&;
    [[nodiscard]] static auto input (IArchive&) -> Type;
  };
}

#include "detail/Violation.ipp"
