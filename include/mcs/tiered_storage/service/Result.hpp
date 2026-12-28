// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <fmt/base.h>
#include <mcs/serialization/Concepts.hpp>
#include <mcs/tiered_storage/service/detail/ResultFactory.fwd.hpp>
#include <mcs/tiered_storage/service/result/Conflict.hpp>
#include <mcs/tiered_storage/service/result/Failed.hpp>
#include <mcs/tiered_storage/service/result/Invalid.hpp>
#include <mcs/tiered_storage/service/result/Status.hpp>
#include <mcs/tiered_storage/service/result/TimedOut.hpp>
#include <mcs/tiered_storage/service/result/Unavailable.hpp>
#include <mcs/tiered_storage/service/result/Unknown.hpp>
#include <mcs/util/is_visitor.hpp>
#include <utility>
#include <variant>

namespace mcs::tiered_storage::service
{
  struct Result
  {
    template<typename Visitor>
      requires ( util::is_visitor
                 < Visitor
                 , result::Status const&
                 , result::Unknown const&
                 , result::Invalid const&
                 , result::Conflict const&
                 , result::Unavailable const&
                 , result::TimedOut const&
                 , result::Failed const&
                 >
               )
      auto visit (Visitor&&) const;

  private:
    Result (result::Status);
    Result (result::Unknown);
    Result (result::Invalid);
    Result (result::Conflict);
    Result (result::Unavailable);
    Result (result::TimedOut);
    Result (result::Failed);

    using Value = std::variant
      < result::Status
      , result::Unknown
      , result::Invalid
      , result::Conflict
      , result::Unavailable
      , result::TimedOut
      , result::Failed
      >;

    Value _value;

    Result (Value);

    friend struct detail::ResultFactory;
    friend struct serialization::Implementation<Result>;
  };
}

namespace fmt
{
  template<>
    struct formatter<mcs::tiered_storage::service::Result>
    {
      template<typename ParseContext>
        constexpr auto parse (ParseContext&);

      template<typename FormatContext>
        auto format
          ( mcs::tiered_storage::service::Result const&
          , FormatContext& context
          ) const -> decltype (context.out());
    };
}

namespace mcs::serialization
{
  template<>
    struct Implementation<tiered_storage::service::Result>
  {
    using Type = tiered_storage::service::Result;

    static auto output (OArchive&, Type const&) -> OArchive&;
    static auto input (IArchive&) -> Type;
  };
}

#include "detail/Result.ipp"
