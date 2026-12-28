// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>
#include <mcs/tiered_storage/service/error/failed/Export.hpp>
#include <mcs/tiered_storage/service/error/failed/Unexpected.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Close.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Read.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Remove.hpp>
#include <mcs/tiered_storage/service/error/failed/io/Write.hpp>
#include <mcs/util/is_visitor.hpp>
#include <string>
#include <string_view>
#include <variant>

namespace mcs::tiered_storage::service::result
{
  struct Failed
  {
  public:
    [[nodiscard]] auto reason() const -> std::string;
    [[nodiscard]] auto type() const -> std::string_view;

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
      auto visit (Visitor&&) const -> decltype(auto);

  private:
    explicit Failed (error::failed::io::Read);
    explicit Failed (error::failed::io::Write);
    explicit Failed (error::failed::io::Close);
    explicit Failed (error::failed::io::Remove);
    explicit Failed (error::failed::Export);
    explicit Failed (error::failed::Unexpected);

    using Cause = std::variant
      < error::failed::io::Read
      , error::failed::io::Write
      , error::failed::io::Close
      , error::failed::io::Remove
      , error::failed::Export
      , error::failed::Unexpected
      >;

    explicit Failed (Cause);

    Cause _cause;

    friend struct service::detail::ResultFactory;
    friend struct serialization::Implementation<Failed>;
  };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::result::Failed>
  {
    using Type = tiered_storage::service::result::Failed;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

#include "detail/Failed.ipp"
