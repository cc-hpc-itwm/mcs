// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <utility>

namespace mcs::tiered_storage::service::error
{
  template<typename Category>
    Artifact<Category>::Artifact
      ( artifact::Path path
      , std::string message
      )
        : Category {std::move (message)}
        , _path {std::move (path)}
    {}

  template<typename Category>
    auto Artifact<Category>::path() const noexcept -> artifact::Path const&
  {
    return _path;
  }
}
