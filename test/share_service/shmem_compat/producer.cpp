// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include "assert_ok.hpp"
#include "read_file.hpp"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <mcs/share_service/shmem_client.hpp>
#include <string>
#include <vector>

#if __cplusplus != MCS_SHMEM_EXPECTED_CXX
# error "SHMEM producer uses an unexpected C++ standard"
#endif

extern "C" auto mcs_shmem_producer
  ( char const*
  , char const*
  , char const*
  , char const*
  ) -> int;

extern "C" auto mcs_shmem_producer
  ( char const* socket
  , char const* prefix
  , char const* payload_path
  , char const* description_path
  ) -> int
{
  auto const payload
    { mcs::test::shmem_compat::read_file<std::vector<char>> (payload_path)
    };

  if (payload.empty())
  {
    throw std::runtime_error {"Payload must not be empty"};
  }

  auto description
    { std::ofstream {description_path, std::ios::binary | std::ios::trunc}
    };
  if (!description)
  {
    throw std::runtime_error
      { std::string {"Cannot open description: "} + description_path
      };
  }

  auto const client
    { mcs::test::shmem_compat::assert_ok
      ( "Cannot connect"
      , mcs::share_service::make_shmem_local_stream_client
        ( mcs::share_service::shmem_client::NumberOfThreads {1U}
        , socket
        )
      )
    };

  auto const chunk
    { mcs::test::shmem_compat::assert_ok
      ( "Cannot create segment"
      , client.create
        ( mcs::share_service::shmem_client::Size
          { static_cast<std::uint64_t> (payload.size())
          }
        , prefix
        )
      )
    };

  description.write
    ( chunk.text()
    , static_cast<std::streamsize> (chunk.text_size())
    );
  description.close();

  if (!description)
  {
    auto const removed {client.remove (chunk)};
    auto message
      { std::string {"Cannot write description: "} + description_path
      };

    if (!removed.ok())
    {
      message += "; cannot clean up segment: ";
      message += removed.error();
    }

    throw std::runtime_error {message};
  }

  auto const span
    { mcs::test::shmem_compat::assert_ok
      ( "Can not attach_mutable"
      , client.attach_mutable (chunk)
      )
    };

  if (span.size() != payload.size())
  {
    throw std::runtime_error {"Unexpected mutable mapping size"};
  }

  std::memcpy (span.data(), payload.data(), payload.size());

  return 0;
}
