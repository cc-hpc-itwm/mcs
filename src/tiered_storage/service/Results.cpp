// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <mcs/serialization/STD/unordered_map.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/service/Results.hpp>
#include <mcs/util/overloaded.hpp>
#include <utility>

namespace mcs::tiered_storage::service
{
  Results::Results (Value value)
    : _value {std::move (value)}
  {}

  auto Results::add (artifact::Path path, Result result) -> void
  {
    _value.emplace (std::move (path), std::move (result));
  }

  auto Results::at (artifact::Path const& path) const -> Result const&
  {
    return _value.at (path);
  }

  auto Results::size() const noexcept -> std::size_t
  {
    return _value.size();
  }

  auto Results::success() const -> bool
  {
    return std::ranges::all_of
      ( _value
      , [] (auto const& value)
        {
          return value.second.visit
            ( util::overloaded
              { [] (result::Status const&) noexcept
                {
                  return true;
                }
              , [] (auto const&) noexcept
                {
                  return false;
                }
              }
            );
        }
      );
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::service::Results>::output
    ( OArchive& archive
    , Type const& value
    ) -> OArchive&
  {
    save (archive, value._value);

    return archive;
  }

  auto Implementation<tiered_storage::service::Results>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {load<Type::Value> (archive)};
  }
}
