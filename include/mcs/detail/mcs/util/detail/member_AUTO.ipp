// Copyright (C) 2025-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#define MCS_UTIL_MEMBER_AUTO_IMPL(_name, ...)   \
  decltype (__VA_ARGS__) _name {__VA_ARGS__}
