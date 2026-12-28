// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <mcs/rpc/Provider.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/control/detail/Dispatcher.hpp>
#include <mcs/util/not_null.hpp>

namespace mcs::tiered_storage::control
{
  template<rpc::is_protocol Protocol>
    struct Provider
  {
    // The service is borrowed and must outlive the executor and its
    // work. Declare it before its io_context so context shutdown and
    // coroutine cleanup happen before service destruction.
    //
    template<typename Executor>
      [[nodiscard]] Provider
        ( Executor&
        , typename Protocol::endpoint
        , util::not_null<Service>
        );

    [[nodiscard]] auto local_endpoint() const -> typename Protocol::endpoint;

  private:
    rpc::Provider
      < Protocol
      , detail::Dispatcher
      , util::not_null<Service>
      > _provider;
  };
}

#include "detail/Provider.ipp"
