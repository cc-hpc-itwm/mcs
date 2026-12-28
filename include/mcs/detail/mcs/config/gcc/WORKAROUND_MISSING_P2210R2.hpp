// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#include <version>

// libstdc++ 11 predates the C++20 split_view correction.
// https://wg21.link/P2210R2
#if defined (_GLIBCXX_RELEASE) && (_GLIBCXX_RELEASE == 11)
#define MCS_CONFIG_GCC_WORKAROUND_MISSING_P2210R2
#endif
