// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <filesystem>

namespace mcs::tiered_storage::control
{
  template<rpc::is_protocol Protocol>
    template<typename Executor>
      Provider<Protocol>::Provider
        ( Executor& executor
        , typename Protocol::endpoint endpoint
        , util::not_null<Service> service
        )
          : _provider {endpoint, executor, service}
  {
    if constexpr (requires { endpoint.path(); })
    {
      std::filesystem::permissions
        ( endpoint.path()
        , std::filesystem::perms::owner_read
          | std::filesystem::perms::owner_write
        , std::filesystem::perm_options::replace
        );
    }
  }

  template<rpc::is_protocol Protocol>
    auto Provider<Protocol>::local_endpoint
      (
      ) const -> typename Protocol::endpoint
  {
    return _provider.local_endpoint();
  }
}
