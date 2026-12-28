// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

// NOLINTNEXTLINE (modernize-concat-nested-namespaces), it is C++11
namespace mcs
{
  namespace test
  {
    namespace shmem_compat
    {
      template<typename Result>
        auto read_file (char const* path) -> Result
      {
        auto file {std::ifstream {path, std::ios::binary}};
        if (!file)
        {
          throw std::runtime_error
            { std::string {"Cannot open '"} + path + "'"
            };
        }

        return Result
          { std::istreambuf_iterator<char> {file}
          , std::istreambuf_iterator<char>{}
          };
      }
    }
  }
}
