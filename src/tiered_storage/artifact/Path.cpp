// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/serialization/STD/filesystem/path.hpp>
#include <mcs/serialization/load.hpp>
#include <mcs/serialization/save.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/is_valid_utf8.hpp>
#include <utility>

namespace mcs::tiered_storage::artifact
{
  Path::Path (util::AbsolutePath value)
    : _value {std::move (value)}
  {
    detail::require_valid_utf8 (_value.path().native());
  }

  auto Path::path() const -> std::filesystem::path
  {
    return _value.path();
  }
}

namespace mcs::serialization
{
  auto Implementation<tiered_storage::artifact::Path>::output
    ( OArchive& archive
    , Type const& path
    ) -> OArchive&
  {
    save (archive, path._value.path());

    return archive;
  }

  auto Implementation<tiered_storage::artifact::Path>::input
    ( IArchive& archive
    ) -> Type
  {
    return Type {util::AbsolutePath {load<std::filesystem::path> (archive)}};
  }
}

namespace std
{
  auto hash<mcs::tiered_storage::artifact::Path>::operator()
    ( mcs::tiered_storage::artifact::Path const& value
    ) const noexcept
    -> size_t
  {
    return hash<std::filesystem::path>{} (value._value.path());
  }
}
