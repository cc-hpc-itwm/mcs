// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

#if defined (__clang__) && (  __clang_major__ == 20                   \
                           || __clang_major__ == 21                   \
                           || __clang_major__ == 22                   \
                           || __clang_major__ == 23                   \
                           )
#define MCS_CONFIG_CLANG_WORKAROUND_BROKEN_TEMPLATED_DTOR_PARSER
// see https://github.com/llvm/llvm-project/issues/46323
#endif
