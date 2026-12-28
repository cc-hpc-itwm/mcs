/* Copyright (C) 2023-2026 Fraunhofer ITWM */
/* License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE */

#include <mcs/share_service/tcp_provider.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

// Compile as C with gcc, then link the C++ implementation with g++.
// MCS_ROOT is the installed SDK prefix. Please use "lib" or "lib64"
// as appropriate for your system. Set PKG_CONFIG_PATH for
// dependencies installed outside system paths. This example assumes
// libfabric and FUSE support. Please omit their pkg-config names when
// MCS was built without those features.
//
// MCS_LIBDIR="$MCS_ROOT/lib64"
// gcc -c tcp_provider.c -I "$MCS_ROOT/include" -o tcp_provider.o
// LIBS="$(pkg-config --libs libfabric fuse3) -pthread -ldl -lrt"
// g++ -L "$MCS_LIBDIR" tcp_provider.o -lmcs -lfmt $LIBS -o tcp_provider.exe
//

static int report_error (int result, char const* function)
{
  if (result != 0)
  {
    fprintf (stderr, "Error in '%s': ec = %i\n", function, result);
  }

  return result;
}

static int destroy
  ( int result
  , struct mcs_share_service_tcp_provider** provider
  )
{
  int const cleanup_result = report_error
    ( mcs_share_service_destroy_tcp_provider (provider)
    , "mcs_share_service_destroy_tcp_provider"
    );

  return result != 0 ? result : cleanup_result;
}

int main (int argc, char** argv)
{
  if (argc != 5)
  {
    fprintf
      ( stderr
      , "usage: %s tcp_version port mcs_share_service_path number_of_threads\n"
        "\n"
        "EXAMPLE: %s 4 0 /tmp/share_service 4\n"
        "EXAMPLE: %s 6 9876 /tmp/share_service 1\n"
      , argv[0]
      , argv[0]
      , argv[0]
      );

    return -99;
  }

  struct mcs_share_service_tcp_provider* provider = NULL;

  {
    int const result = report_error
      ( mcs_share_service_create_tcp_provider
          ( atoi (argv[1])
          , (unsigned short int) (atoi (argv[2]))
          , argv[3]
          , atoi (argv[4])
          , &provider
          )
      , "mcs_share_service_create_tcp_provider"
      );

    if (result != 0)
    {
      return result;
    }
  }

  {
    int const result = report_error
      ( mcs_share_service_stop_tcp_provider_on_signal (provider, SIGINT)
      , "mcs_share_service_stop_tcp_provider_on_signal"
      );

    if (result != 0)
    {
      return destroy (result, &provider);
    }
  }

  {
    int const result = report_error
      ( mcs_share_service_stop_tcp_provider_on_signal (provider, SIGTERM)
      , "mcs_share_service_stop_tcp_provider_on_signal"
      );

    if (result != 0)
    {
      return destroy (result, &provider);
    }
  }

  {
    int const result = report_error
      ( mcs_share_service_run_tcp_provider (provider)
      , "mcs_share_service_run_tcp_provider"
      );

    return destroy (result, &provider);
  }
}
