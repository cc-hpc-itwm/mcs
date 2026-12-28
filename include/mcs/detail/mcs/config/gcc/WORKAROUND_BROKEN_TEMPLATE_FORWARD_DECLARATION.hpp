// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#if defined (__GNUC__) && (__GNUC__ == 11)
#define MCS_CONFIG_GCC_WORKAROUND_BROKEN_TEMPLATE_FORWARD_DECLARATION
// see https://godbolt.org/z/fhrKor51E
#endif
