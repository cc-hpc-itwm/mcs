// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#if defined (__GNUC__) && (  __GNUC__ == 12                           \
                          || __GNUC__ == 13                           \
                          || __GNUC__ == 14                           \
                          )
#define MCS_CONFIG_GCC_WORKAROUND_FALSE_WARNING_WITH_DEFAULT_COMPARE
#endif
