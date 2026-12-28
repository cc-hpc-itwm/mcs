// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <asio/local/stream_protocol.hpp>
#include <cstdlib>
#include <filesystem>
#include <fmt/format.h>
#include <iterator>
#include <mcs/core/storage/implementation/Files.hpp>
#include <mcs/core/storage/implementation/Heap.hpp>
#include <mcs/core/storage/implementation/SHMEM.hpp>
#include <mcs/core/storage/implementation/Virtual.hpp>
#include <mcs/fuse/low_level.hpp>
#include <mcs/fuse_storage/content/select.hpp>
#include <mcs/fuse_storage/main.hpp>
#include <mcs/fuse_storage/option.hpp>
#include <mcs/rpc/ScopedRunningIOContext.hpp>
#include <mcs/tiered_storage/Service.hpp>
#include <mcs/tiered_storage/bin/provider/Options.hpp>
#include <mcs/tiered_storage/bin/provider/make_configuration.hpp>
#include <mcs/tiered_storage/bin/socket_path.hpp>
#include <mcs/tiered_storage/control/Provider.hpp>
#include <mcs/tiered_storage/service/error/unavailable/Aborted.hpp>
#include <mcs/util/TemporaryDirectory.hpp>
#include <mcs/util/TemporaryFile.hpp>
#include <mcs/util/arguments/Owned.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/command_line/Parsed.hpp>
#include <mcs/util/daemon.hpp>
#include <mcs/util/daemon/option.hpp>
#include <mcs/util/main.hpp>
#include <mcs/util/syscall/getpid.hpp>
#include <mcs/util/type/List.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace
{
  namespace option
  {
    using mcs::tiered_storage::bin::provider::option::backing;
    using mcs::tiered_storage::bin::provider::option::
      backing_poll_milliseconds;
    using mcs::tiered_storage::bin::provider::option::
      export_queue_capacity;
    using mcs::tiered_storage::bin::provider::option::export_worker_count;
    using mcs::tiered_storage::bin::provider::option::
      import_queue_capacity;
    using mcs::tiered_storage::bin::provider::option::import_worker_count;
    using mcs::tiered_storage::bin::provider::option::
      transfer_buffer_bytes;
    using mcs::fuse_storage::option::content;
    using mcs::fuse_storage::option::fuse_embedding;
    using mcs::tiered_storage::bin::provider::option::control_path;
    using mcs::util::daemon::option::foreground_name;
    using mcs::fuse_storage::option::mountpoint;
    using mcs::fuse_storage::option::storage;
    using mcs::fuse_storage::option::storage_chunk_description;
    using mcs::fuse_storage::option::storage_segment_create;
    using mcs::fuse_storage::option::storage_segment_remove;
    using mcs::fuse_storage::option::storage_size_max;
    using mcs::fuse_storage::option::storage_size_used;
  }

  using SupportedStorageImplementations = mcs::util::type::List
    < mcs::core::storage::implementation::Files
    , mcs::core::storage::implementation::Heap
    , mcs::core::storage::implementation::SHMEM
    , mcs::core::storage::implementation::Virtual
    >;

  auto print_usage()
  {
    fmt::print
      ( R"(Usage:
  mcs_tiered_storage_provider_fuse [{0}]
    --{1} CONTENT --{2} MOUNTPOINT
    --{3} BACKING --{4} CONTROL_PATH [SERVICE_OPTIONS]
    ['[[{17}' FUSE_OPTIONS '{17}]]']

Run the node-local tiered-storage FUSE service.
The mountpoint, backing, and control directories must be disjoint.
Daemonizes by default. Returns once the mount and control socket are ready.

Required options:
  --{1} CONTENT                   File-content implementation.
  --{2} MOUNTPOINT             Node-local FUSE mountpoint.
  --{3} BACKING                   Shared backing directory.
  --{4} CONTROL_PATH         New directory for socket and PID.

Optional flags:
  {0}             Run in the foreground.

Embedding:
  '[[{17}' FUSE_OPTIONS '{17}]]' forwards native libfuse arguments.
  Sections may repeat. A missing closing tag is an error.
  Embedded -f or -d also selects foreground operation.

Service options (positive decimal integers):
  --{5} N   Poll interval in ms (default: 250).
  --{6} N       Copy buffer bytes (default: 1048576).
  --{7} N         Export workers (default: 1).
  --{8} N       Queued exports (default: 64).
  --{9} N         Import workers (default: 1).
  --{10} N       Queued imports (default: 64).

Values:
  CONTENT  'Vector', 'Realloc', or 'Storage'

'Storage' options (all required for --{1} Storage):
  --{11} EXPRESSION                    Storage backend.
  --{12} EXPRESSION           Maximum storage size.
  --{13} EXPRESSION          Used storage size.
  --{14} EXPRESSION     Segment creation.
  --{15} EXPRESSION     Segment removal.
  --{16} EXPRESSION  Chunk description.

Examples:
  Vector:
  mcs_tiered_storage_provider_fuse \
    --{1} 'Vector' \
    --{2} /mnt/mcs \
    --{3} /shared/mcs \
    --{4} /run/mcs/control

  Realloc:
  mcs_tiered_storage_provider_fuse \
    --{1} 'Realloc' \
    --{2} /mnt/mcs \
    --{3} /shared/mcs \
    --{4} /run/mcs/control

  Storage with Files:
  mkdir -p /local/mcs
  mcs_tiered_storage_provider_fuse \
    --{1} 'Storage' \
    --{11} 'Files (Prefix "/local/mcs", Limit 1073741824)' \
    --{12} 'Files::Size::Max()' \
    --{13} 'Files::Size::Used()' \
    --{14} \
      'Files::Segment::Create (Files::Segment::OnRemove::Remove())' \
    --{15} 'Files::Segment::Remove (Nothing)' \
    --{16} 'Files::Chunk::Description()' \
    --{2} /mnt/mcs \
    --{3} /shared/mcs \
    --{4} /run/mcs/control

  Storage with Heap:
  mcs_tiered_storage_provider_fuse \
    --{1} 'Storage' \
    --{11} 'Heap (Limit 1073741824)' \
    --{12} 'Heap::Size::Max()' \
    --{13} 'Heap::Size::Used()' \
    --{14} 'Heap::Segment::Create (Nothing)' \
    --{15} 'Heap::Segment::Remove()' \
    --{16} 'Heap::Chunk::Description()' \
    --{2} /mnt/mcs \
    --{3} /shared/mcs \
    --{4} /run/mcs/control

  Storage with SHMEM:
  mcs_tiered_storage_provider_fuse \
    --{1} 'Storage' \
    --{11} 'SHMEM (Prefix "mcs-tiered", Limit 1073741824)' \
    --{12} 'SHMEM::Size::Max()' \
    --{13} 'SHMEM::Size::Used()' \
    --{14} \
      'SHMEM::Segment::Create (SHMEM::Segment::AccessMode(384), Nothing)' \
    --{15} 'SHMEM::Segment::Remove()' \
    --{16} 'SHMEM::Chunk::Description()' \
    --{2} /mnt/mcs \
    --{3} /shared/mcs \
    --{4} /run/mcs/control

  Storage with Virtual:
  mcs_tiered_storage_provider_fuse \
    --{1} 'Storage' \
    --{11} 'Virtual ("/path/to/libmcs_storage.so", [])' \
    --{12} 'Import_C_API::Size::Max([])' \
    --{13} 'Import_C_API::Size::Used([])' \
    --{14} 'Import_C_API::Segment::Create ([])' \
    --{15} 'Import_C_API::Segment::Remove ([])' \
    --{16} 'Import_C_API::Chunk::Description([])' \
    --{2} /mnt/mcs \
    --{3} /shared/mcs \
    --{4} /run/mcs/control

Native FUSE options (use within the embedding):
)"
      , mcs::util::daemon::option::foreground
      , option::content
      , option::mountpoint
      , option::backing
      , option::control_path
      , option::backing_poll_milliseconds
      , option::transfer_buffer_bytes
      , option::export_worker_count
      , option::export_queue_capacity
      , option::import_worker_count
      , option::import_queue_capacity
      , option::storage
      , option::storage_size_max
      , option::storage_size_used
      , option::storage_segment_create
      , option::storage_segment_remove
      , option::storage_chunk_description
      , option::fuse_embedding
      );

    ::fuse_cmdline_help();
    ::fuse_lowlevel_help();
  }

  [[nodiscard]] auto fs_main
    ( mcs::util::command_line::Parsed const& parsed
    , char const* program
    , mcs::util::Daemon& daemon
    ) -> int
  {
    auto const mountpoint
      { mcs::tiered_storage::configuration::Mountpoint
        { std::filesystem::absolute (parsed.at (option::mountpoint))
        }
      };
    auto const backing
      { mcs::tiered_storage::configuration::Backing
        { std::filesystem::absolute (parsed.at (option::backing))
        }
      };
    auto const control_path
      { std::filesystem::absolute (parsed.at (option::control_path))
      };
    auto const configuration
      { mcs::tiered_storage::bin::provider::make_configuration
        ( mountpoint
        , backing
        , control_path
        , parsed
        )
      };

    return mcs::fuse_storage::content::selection::select
      < SupportedStorageImplementations
      >
      ( mcs::fuse_storage::content::selection::Arguments {parsed}
      , [&]<mcs::fuse_storage::is_content Content>
          (typename Content::State state)
        {
          auto fuse_arguments {std::vector<char const*> {program}};
          std::ranges::copy
            ( parsed.embedded (option::fuse_embedding)
            , std::back_inserter (fuse_arguments)
            );
          // MCS daemonizes before creating workers, so FUSE must not fork.
          fuse_arguments.emplace_back ("-f");
          fuse_arguments.emplace_back (parsed.at (option::mountpoint).data());

          std::filesystem::create_directories (control_path.parent_path());

          auto const control_directory
            { mcs::util::TemporaryDirectory {control_path}
            };

          std::filesystem::create_directories (mountpoint.path());
          std::filesystem::create_directories (backing.path());
          std::filesystem::permissions
            ( control_directory.path()
            , std::filesystem::perms::owner_all
            , std::filesystem::perm_options::replace
            );

          auto service
            { mcs::tiered_storage::Service {configuration}
            };

          // Let FUSE own process signals so its loop also stops.
          // Blocking control handlers must not monopolize the executor
          // needed by asynchronous waits. Two threads provide headroom,
          // not a guarantee against arbitrary concurrent blocking calls.
          //
          auto control_context
            { mcs::rpc::ScopedRunningIOContext
              { mcs::rpc::ScopedRunningIOContext::NumberOfThreads {2U}
              }
            };

          auto provider
            { mcs::tiered_storage::control::Provider
                < asio::local::stream_protocol
                >
                  { control_context
                  , asio::local::stream_protocol::endpoint
                    { mcs::tiered_storage::bin::socket_path
                      ( control_directory.path()
                      )
                    }
                  , std::addressof (service)
                  }
            };

          auto const pid_information
            { mcs::util::TemporaryFile
              { control_directory.path() / "PID"
              , "{}"
              , mcs::util::syscall::getpid()
              }
            };

          auto started {false};

          auto const result
            { mcs::fuse_storage::main<Content>
              ( []
                {
                  ::fuse_cmdline_help();
                  ::fuse_lowlevel_help();
                }
              , mcs::util::arguments::View
                { fuse_arguments.data(), fuse_arguments.size()
                }
              , std::move (state)
              , [&]
                {
                  daemon.ready();

                  started = true;
                }
              )
            };

          if (!started)
          {
            if (result != EXIT_SUCCESS)
            {
              throw std::runtime_error {"FUSE startup failed"};
            }

            daemon.ready();
          }

          try
          {
            service.finalize();
          }
          catch
            ( mcs::tiered_storage::service::error::unavailable::Aborted const&
            )
          {
            // Explicit abort opts out of finalization on unmount.
            return result;
          }

          return result;
        }
      );
  }
}

auto main (int argc, char const** argv) noexcept -> int
{
  return mcs::util::main
    ( argc
    , argv
    , [] (mcs::util::arguments::View)
      {
        print_usage();
      }
    , [] (mcs::util::arguments::View arguments)
      {
        auto const schema
          { mcs::fuse_storage::content::selection::options::schema()
          . add (option::mountpoint)
          . add (option::backing)
          . add (option::control_path)
          . add (option::backing_poll_milliseconds)
          . add (option::transfer_buffer_bytes)
          . add (option::export_worker_count)
          . add (option::export_queue_capacity)
          . add (option::import_worker_count)
          . add (option::import_queue_capacity)
          . add (option::foreground_name)
          . embedding (option::fuse_embedding)
          };
        auto const parsed {arguments.from (1UL).parse (schema)};

        auto const foreground
          { parsed.embedded (option::fuse_embedding)
            . contains_any_of ({"-f", "-d"})
          };

        auto const run
          { [&] (mcs::util::arguments::View, mcs::util::Daemon& daemon)
            {
              return fs_main (parsed, arguments.at (0), daemon);
            }
          };

        if (foreground && !parsed.flag (option::foreground_name))
        {
          auto foreground_arguments {mcs::util::arguments::Owned {arguments}};
          foreground_arguments += mcs::util::daemon::option::foreground;

          return mcs::util::daemonize (foreground_arguments.view(), run);
        }

        return mcs::util::daemonize (arguments, run);
      }
    );
}
