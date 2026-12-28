// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mcs/tiered_storage/Configuration.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/artifact/Path.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/artifact/persistence/Persistent.hpp>
#include <mcs/tiered_storage/configuration/Backing.hpp>
#include <mcs/tiered_storage/configuration/Mountpoint.hpp>

auto main() -> int
{
  namespace storage = mcs::tiered_storage;

  auto const temporary {std::filesystem::current_path() / "tiered-data"};
  if (!std::filesystem::create_directory (temporary))
  {
    return EXIT_FAILURE;
  }

  auto const mount {temporary / "mount"};
  auto const backing {temporary / "backing"};
  if (  !std::filesystem::create_directory (mount)
     || !std::filesystem::create_directory (backing)
     )
  {
    return EXIT_FAILURE;
  }

  auto service
    { storage::Service
      { storage::Configuration
        { storage::configuration::Mountpoint {mount}
        , storage::configuration::Backing {backing}
        }
      }
    };

  auto const path {storage::artifact::Path {mount / "artifact"}};
  auto const persistence
    { storage::artifact::Persistence
      {storage::artifact::persistence::Persistent{}}
    };
  {
    auto file {std::ofstream {path.path()}};
    file << "data";
    file.close();
    if (!file)
    {
      return EXIT_FAILURE;
    }
  }

  if (!service.produced ({{path, persistence}}).success())
  {
    return EXIT_FAILURE;
  }

  service.finalize();

  if (  !std::filesystem::exists (backing / "artifact")
     || !service.forget ({path}).success()
     || std::filesystem::exists (path.path())
     || std::filesystem::exists (backing / "artifact")
     )
  {
    return EXIT_FAILURE;
  }

     auto const catalog {service.list()};
     if (!catalog.success() || catalog.size() != 1UL)
     {
       return EXIT_FAILURE;
     }

  return EXIT_SUCCESS;
}
