// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include "assert_ok.hpp"
#include "read_file.hpp"
#include <algorithm>
#include <mcs/share_service/shmem_client.hpp>
#include <stdexcept>
#include <string>
#include <vector>

#if __cplusplus != MCS_SHMEM_EXPECTED_CXX
# error "SHMEM consumer uses an unexpected C++ standard"
#endif

extern "C" auto mcs_shmem_consumer
  ( char const*
  , char const*
  , char const*
  ) -> int;

extern "C" auto mcs_shmem_consumer
  ( char const* socket
  , char const* description_path
  , char const* payload_path
  ) -> int
{
  auto const description
    { mcs::test::shmem_compat::read_file<std::string> (description_path)
    };
  auto const payload
    { mcs::test::shmem_compat::read_file<std::vector<unsigned char>>
        (payload_path)
    };
  auto const chunk
    { mcs::test::shmem_compat::assert_ok
      ( "Can not create chunk"
      , mcs::share_service::shmem_client::Chunk
        { description.c_str()
        , description.size()
        }
      )
    };
  auto const client
    { mcs::test::shmem_compat::assert_ok
      ( "Can not connect"
      , mcs::share_service::make_shmem_local_stream_client
        ( mcs::share_service::shmem_client::NumberOfThreads {1U}
        , socket
        )
      )
    };
  auto const span
    { mcs::test::shmem_compat::assert_ok
      ( "Can not attach_const"
      , client.attach_const (chunk)
      )
    };

  if (span.size() != payload.size())
  {
    throw std::runtime_error
      { "Expected segment size " + std::to_string (payload.size())
      + ", got " + std::to_string (span.size())
      };
  }

  auto const mismatch
    { std::mismatch
      ( payload.begin(), payload.end()
      , static_cast<unsigned char const*> (span.data())
      )
    };

  if (mismatch.first != payload.end())
  {
    throw std::runtime_error
      { "Byte mismatch at "
      + std::to_string (mismatch.first - payload.begin())
      + ": expected " + std::to_string (*mismatch.first)
      + ", got " + std::to_string (*mismatch.second)
      };
  }

  return 0;
}
