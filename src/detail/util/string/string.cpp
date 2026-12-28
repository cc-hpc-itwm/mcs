// Copyright (C) 2022-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <mcs/util/string.hpp>

namespace mcs::util
{
  string::operator std::string() const
  {
    return _str;
  }
}

namespace std
{
  auto hash<mcs::util::string>::operator()
    ( mcs::util::string const& x
    ) const noexcept -> size_t
  {
    return std::invoke (_hash, x._str);
  }
}
