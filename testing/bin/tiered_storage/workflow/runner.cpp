// Copyright (C) 2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fmt/format.h>
#include <iterator>
#include <mcs/config/gcc/WORKAROUND_MISSING_P2210R2.hpp>
#include <mcs/core/memory/Size.hpp>
#include <mcs/core/storage/MaxSize.hpp>
#include <mcs/core/storage/implementation/Files.hpp>
#include <mcs/core/storage/implementation/SHMEM.hpp>
#include <mcs/fuse_storage/option.hpp>
#include <mcs/testing/core/storage/implementation/Heap.hpp>
#include <mcs/testing/core/storage/implementation/Virtual.hpp>
#include <mcs/testing/syscall/_exit.hpp>
#include <mcs/testing/syscall/execvp.hpp>
#include <mcs/testing/syscall/kill.hpp>
#include <mcs/testing/syscall/waitpid_retrying_on_interrupt.hpp>
#include <mcs/testing/tiered_storage/workflow/artifact/Description.hpp>
#include <mcs/testing/tiered_storage/workflow/graph/Description.hpp>
#include <mcs/testing/tiered_storage/workflow/graph/Graph.hpp>
#include <mcs/testing/tiered_storage/workflow/placement/Plan.hpp>
#include <mcs/tiered_storage/artifact/Persistence.hpp>
#include <mcs/tiered_storage/bin/control/Options.hpp>
#include <mcs/tiered_storage/bin/socket_path.hpp>
#include <mcs/util/FMT/STD/exception.hpp>
#include <mcs/util/FMT/print_noexcept.hpp>
#include <mcs/util/TemporaryDirectory.hpp>
#include <mcs/util/arguments/View.hpp>
#include <mcs/util/command_line/Parsed.hpp>
#include <mcs/util/command_line/Schema.hpp>
#include <mcs/util/command_line/option/Parameter.hpp>
#include <mcs/util/daemon/option.hpp>
#include <mcs/util/main.hpp>
#include <mcs/util/overloaded.hpp>
#include <mcs/util/read/ParseError.hpp>
#include <mcs/util/read/integer.hpp>
#include <mcs/util/read/read.hpp>
#include <mcs/util/read_file.hpp>
#include <mcs/util/string.hpp>
#include <mcs/util/syscall/fork.hpp>
#include <mcs/util/syscall/getpid.hpp>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <sys/wait.h>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
  namespace option
  {
    using mcs::util::command_line::option::Parameter;
    using Presence = Parameter::Presence;
    using mcs::tiered_storage::bin::control::option::control_path;
    using mcs::tiered_storage::bin::control::option::correlation_id;
    using mcs::fuse_storage::option::mountpoint;
    using mcs::tiered_storage::bin::control::option::output;
    using mcs::tiered_storage::bin::control::option::path;
    using mcs::tiered_storage::bin::control::option::path_persistence;
    using mcs::fuse_storage::option::storage;
    using mcs::fuse_storage::option::storage_chunk_description;
    using mcs::fuse_storage::option::storage_segment_create;
    using mcs::fuse_storage::option::storage_segment_remove;
    using mcs::fuse_storage::option::storage_size_max;
    using mcs::fuse_storage::option::storage_size_used;
    using mcs::tiered_storage::bin::control::option::timeout_milliseconds;
    constexpr auto artifact_size {Parameter {"artifact-size"}};
    constexpr auto backing {Parameter {"backing"}};
    constexpr auto block_size {Parameter {"block-size", Presence::Optional{}}};
    constexpr auto branch_lengths {Parameter {"branch-lengths", Presence::Optional{}}};
    constexpr auto content {Parameter {"content", Presence::Optional{}}};
    constexpr auto control {Parameter {"control"}};
    constexpr auto filesystem {Parameter {"filesystem"}};
    constexpr auto graph {Parameter {"graph"}};
    constexpr auto length {Parameter {"length", Presence::Optional{}}};
    constexpr auto local_base {Parameter {"local-base", Presence::Optional{}}};
    constexpr auto nodes {Parameter {"nodes"}};
    constexpr auto persistent_fraction {Parameter {"persistent-fraction", Presence::Optional{}}};
    constexpr auto prefix_length {Parameter {"prefix-length", Presence::Optional{}}};
    constexpr auto same_node_probability {Parameter {"same-node-probability", Presence::Optional{}}};
    constexpr auto seed {Parameter {"seed"}};
    constexpr auto suffix_length {Parameter {"suffix-length", Presence::Optional{}}};
  }

  [[nodiscard]] auto schema() -> mcs::util::command_line::Schema
  {
    return mcs::util::command_line::Schema{}
      . add (option::filesystem)
      . add (option::control)
      . add (option::backing)
      . add (option::nodes)
      . add (option::artifact_size)
      . add (option::seed)
      . add (option::graph)
      . add (option::length)
      . add (option::prefix_length)
      . add (option::branch_lengths)
      . add (option::suffix_length)
      . add (option::content)
      . add (option::block_size)
      . add (option::same_node_probability)
      . add (option::persistent_fraction)
      . add (option::local_base)
      ;
  }

  template<typename Integer>
    [[nodiscard]] auto integer
      ( std::string_view text
      , std::string_view name
      ) -> Integer
  try
  {
    return mcs::util::read::read<Integer> (text.data(), text.size());
  }
  catch (mcs::util::read::ParseError const&)
  {
    std::throw_with_nested
      ( std::invalid_argument
        { fmt::format ("invalid integer option --{}", name)
        }
      );
  }

  [[nodiscard]] auto branch_lengths
    ( std::string_view text
    ) -> std::vector<std::size_t>
  try
  {
    auto result {std::vector<std::size_t>{}};

#if defined (MCS_CONFIG_GCC_WORKAROUND_MISSING_P2210R2)
    if (text.empty())
    {
      return result;
    }

    for (;;)
    {
      auto const comma {text.find (',')};
      auto const part {text.substr (0, comma)};
      result.emplace_back
        ( mcs::util::read::read<std::size_t> (part.data(), part.size())
        );
      if (comma == std::string_view::npos)
      {
        break;
      }
      text.remove_prefix (comma + 1);
    }
#else
    std::ranges::transform
      ( text | std::views::split (',')
      , std::back_inserter (result)
      , [] (auto const& part)
        {
          return mcs::util::read::read<std::size_t>
            ( part.data()
            , part.size()
            );
        }
      );
#endif

    return result;
  }
  catch (mcs::util::read::ParseError const&)
  {
    std::throw_with_nested
      ( std::invalid_argument
        { fmt::format ("invalid --{}", option::branch_lengths)
        }
      );
  }

  [[nodiscard]] auto fraction
    ( std::string_view text
    , std::string_view name
    ) -> double
  {
    auto consumed {std::size_t {0}};
    auto const value {std::stod (std::string {text}, &consumed)};

    if (consumed != text.size() || !std::isfinite (value))
    {
      throw std::invalid_argument
        { fmt::format ("--{} must be a finite number", name)
        };
    }

    return value;
  }

  [[nodiscard]] auto generate_graph
    ( mcs::util::command_line::Parsed const& options
    ) -> mcs::testing::tiered_storage::workflow::graph::Graph
  {
    namespace graph = mcs::testing::tiered_storage::workflow::graph;

    if (options.at (option::graph) == "chain")
    {
      return graph::chain::generate
        ( graph::chain::Description
          { .length = integer<std::size_t>
                      ( options.at (option::length)
                      , option::length
                      )
          }
        );
    }

    if (options.at (option::graph) == "fork-and-join")
    {
      return graph::fork_and_join::generate
        ( graph::fork_and_join::Description
          { .prefix_length = integer<std::size_t>
                             ( options.at (option::prefix_length)
                             , option::prefix_length
                             )
          , .branch_lengths = branch_lengths
                              ( options.at (option::branch_lengths)
                              )
          , .suffix_length = integer<std::size_t>
                             ( options.at (option::suffix_length)
                             , option::suffix_length
                             )
          }
        );
    }

    throw std::invalid_argument
      { fmt::format ( "--{0} must be chain or fork-and-join"
                    , option::graph
                    )
      };
  }

  struct Process
  {
    [[nodiscard]] explicit Process (std::vector<std::string> arguments)
      : _identifier {mcs::util::syscall::fork()}
    {
      if (_identifier == 0)
      {
        auto raw {std::vector<char*>{}};
        raw.reserve (arguments.size() + 1UL);

        std::ranges::transform
          ( arguments
          , std::back_inserter (raw)
          , [] (auto& argument) noexcept
            {
              return argument.data();
            }
          );
        raw.emplace_back (nullptr);

        try
        {
          mcs::testing::syscall::execvp (raw.front(), raw.data());
        }
        catch (...)
        {
          mcs::util::FMT::print_noexcept
            ( stderr
            , "executing '{}' failed: {}\n"
            , arguments.front()
            , std::current_exception()
            );

          mcs::testing::syscall::_exit (127);
        }
      }
    }

    auto wait() -> void
    {
      if (_identifier <= 0)
      {
        return;
      }

      auto status {int{}};

      mcs::testing::syscall::waitpid_retrying_on_interrupt
        ( _identifier
        , &status
        , 0
        );
      _identifier = -1;

      if (!WIFEXITED (status) || WEXITSTATUS (status) != 0)
      {
        throw std::runtime_error {"child process failed"};
      }
    }

    auto terminate() noexcept -> void
    {
      if (_identifier <= 0)
      {
        return;
      }

      try
      {
        mcs::testing::syscall::kill (_identifier, SIGTERM);

        auto ignored {int{}};
        auto const deadline
          { std::chrono::steady_clock::now() + std::chrono::seconds {2}
          };

        while
          ( mcs::testing::syscall::waitpid_retrying_on_interrupt
            ( _identifier, &ignored, WNOHANG
            ) == 0
          )
        {
          if (std::chrono::steady_clock::now() >= deadline)
          {
            mcs::util::FMT::print_noexcept
              ( stderr
              , "child {} did not stop after SIGTERM; sending SIGKILL\n"
              , _identifier
              );
            mcs::testing::syscall::kill (_identifier, SIGKILL);
            mcs::testing::syscall::waitpid_retrying_on_interrupt
              ( _identifier
              , &ignored
              , 0
              );

            break;
          }

          std::this_thread::sleep_for (std::chrono::milliseconds {10});
        }
      }
      catch (...)
      {
        mcs::util::FMT::print_noexcept
          ( stderr
          , "terminating child {} failed: {}\n"
          , _identifier
          , std::current_exception()
          );
      }

      _identifier = -1;
    }

    Process (Process const&) = delete;
    Process (Process&& other) noexcept
      : _identifier {std::exchange (other._identifier, -1)}
    {}
    auto operator= (Process const&) -> Process& = delete;
    auto operator= (Process&&) -> Process& = delete;
    ~Process() noexcept
    {
      terminate();
    }

  private:
    pid_t _identifier;
  };

  auto run (std::vector<std::string> arguments) -> void
  {
    auto process {Process {std::move (arguments)}};

    process.wait();
  }

  [[nodiscard]] auto mounted (std::filesystem::path const& path) -> bool
  {
    auto const mounts {mcs::util::read_file ("/proc/self/mountinfo")};
    auto const needle {fmt::format (" {} ", path.string())};

    return !std::ranges::search (mounts, needle).empty();
  }

  [[nodiscard]] auto filesystem_arguments
    ( std::string const& filesystem
    , std::string const& content
    , std::filesystem::path const& root
    , std::filesystem::path const& backing
    ) -> std::vector<std::string>
  {
    auto result {std::vector<std::string> {filesystem}};

    if (content == "Vector" || content == "Realloc")
    {
      result.insert
        ( std::end (result)
        , {fmt::format ("--{}", option::content), content}
        );
    }
    else if (content == "StorageHeap")
    {
      result.insert
        ( std::end (result)
        , { fmt::format ("--{0}", option::content), "Storage"
          , fmt::format ("--{0}", option::storage)
          , "Heap (Limit 67108864)"
          , fmt::format ("--{0}", option::storage_size_max)
          , "Heap::Size::Max()"
          , fmt::format ("--{0}", option::storage_size_used)
          , "Heap::Size::Used()"
          , fmt::format ("--{0}", option::storage_segment_create)
          , "Heap::Segment::Create (Nothing)"
          , fmt::format ("--{0}", option::storage_segment_remove)
          , "Heap::Segment::Remove()"
          , fmt::format ("--{0}", option::storage_chunk_description)
          , "Heap::Chunk::Description()"
          }
        );
    }
    else if (content == "StorageFiles")
    {
      auto const prefix
        { mcs::core::storage::implementation::Files::Prefix
          { .value = root / "storage"
          }
        };
      std::filesystem::create_directories (prefix.value);

      result.insert
        ( std::end (result)
        , { fmt::format ("--{0}", option::content), "Storage"
          , fmt::format ("--{0}", option::storage)
          , fmt::format ("Files ({}, Limit 67108864)", prefix)
          , fmt::format ("--{0}", option::storage_size_max)
          , "Files::Size::Max()"
          , fmt::format ("--{0}", option::storage_size_used)
          , "Files::Size::Used()"
          , fmt::format ("--{0}", option::storage_segment_create)
          , "Files::Segment::Create (Files::Segment::OnRemove::Remove())"
          , fmt::format ("--{0}", option::storage_segment_remove)
          , "Files::Segment::Remove (Nothing)"
          , fmt::format ("--{0}", option::storage_chunk_description)
          , "Files::Chunk::Description()"
          }
        );
    }
    else if (content == "StorageSHMEM")
    {
      auto const prefix
        { mcs::core::storage::implementation::SHMEM::Prefix
          { .value = mcs::util::string
                     { fmt::format ( "mcs-tiered-{}-{}"
                                   , mcs::util::syscall::getpid()
                                   , root.filename().string()
                                   )
                     }
          }
        };

      result.insert
        ( std::end (result)
        , { fmt::format ("--{0}", option::content), "Storage"
          , fmt::format ("--{0}", option::storage)
          , fmt::format ("SHMEM ({}, Limit 67108864)", prefix)
          , fmt::format ("--{0}", option::storage_size_max)
          , "SHMEM::Size::Max()"
          , fmt::format ("--{0}", option::storage_size_used)
          , "SHMEM::Size::Used()"
          , fmt::format ("--{0}", option::storage_segment_create)
          , "SHMEM::Segment::Create (SHMEM::Segment::AccessMode (384), Nothing)"
          , fmt::format ("--{0}", option::storage_segment_remove)
          , "SHMEM::Segment::Remove()"
          , fmt::format ("--{0}", option::storage_chunk_description)
          , "SHMEM::Chunk::Description()"
          }
        );
    }
    else if (content == "StorageVirtual")
    {
      using Heap = mcs::testing::core::storage::implementation::Heap;
      using Virtual
        = mcs::testing::core::storage::implementation::Virtual<Heap>
        ;
      auto const storage
        { Virtual
          { mcs::core::storage::MaxSize::Limit
            { mcs::core::memory::make_size (67108864UL)
            }
          }
        };

      result.insert
        ( std::end (result)
        , { fmt::format ("--{0}", option::content), "Storage"
          , fmt::format ("--{0}", option::storage)
          , fmt::format ("{}", storage.parameter_create())
          , fmt::format ("--{0}", option::storage_size_max)
          , fmt::format ("{}", storage.parameter_size_max())
          , fmt::format ("--{0}", option::storage_size_used)
          , fmt::format ("{}", storage.parameter_size_used())
          , fmt::format ("--{0}", option::storage_segment_create)
          , fmt::format ("{}", storage.parameter_segment_create())
          , fmt::format ("--{0}", option::storage_segment_remove)
          , fmt::format ("{}", storage.parameter_segment_remove())
          , fmt::format ("--{0}", option::storage_chunk_description)
          , fmt::format ("{}", storage.parameter_chunk_description())
          }
        );
    }
    else
    {
      throw std::invalid_argument
        { fmt::format ( "--{0} must be Vector, Realloc, StorageFiles,"
                        " StorageHeap, StorageSHMEM, or StorageVirtual"
                      , option::content
                      )
        };
    }

    result.insert
      ( std::end (result)
      , { fmt::format ("--{0}", option::mountpoint), (root / "mount").string()
        , fmt::format ("--{0}", option::backing), backing.string()
        , fmt::format ("--{0}", option::control_path), (root / "run").string()
        , mcs::util::daemon::option::foreground
        }
      );

    return result;
  }

  struct Node
  {
    [[nodiscard]] Node
      ( std::filesystem::path root
      , std::filesystem::path const& backing
      , std::string const& filesystem
      , std::string const& content
      )
        : _mountpoint {root / "mount"}
        , _control_path {root / "run"}
        , _process {filesystem_arguments (filesystem, content, root, backing)}
    {
      auto const socket
        { mcs::tiered_storage::bin::socket_path (_control_path)
        };
      auto const deadline
        { std::chrono::steady_clock::now() + std::chrono::seconds {10}
        };

      while (  !std::filesystem::is_socket (socket)
            || !mounted (_mountpoint)
            )
      {
        if (std::chrono::steady_clock::now() >= deadline)
        {
          throw std::runtime_error {"tiered filesystem readiness timed out"};
        }

        std::this_thread::sleep_for (std::chrono::milliseconds {10});
      }
    }

    auto unmount() -> void
    {
      run ( std::vector<std::string>
            { "fusermount3", "-u", _mountpoint.string()
            }
          );

      _process.wait();
    }

    [[nodiscard]] auto mountpoint
      (
      ) const noexcept -> std::filesystem::path const&
    {
      return _mountpoint;
    }

    [[nodiscard]] auto control_path
      (
      ) const noexcept -> std::filesystem::path const&
    {
      return _control_path;
    }

  private:
    std::filesystem::path _mountpoint;
    std::filesystem::path _control_path;

    Process _process;
  };

  [[nodiscard]] auto persistence_name
    ( mcs::tiered_storage::artifact::Persistence const& value
    ) -> std::string
  {
    namespace persistence = mcs::tiered_storage::artifact::persistence;

    return value.visit
      ( mcs::util::overloaded
        { [] (persistence::Temporary const&) noexcept
          {
            return "temporary";
          }
        , [] (persistence::Persistent const&) noexcept
          {
            return "persistent";
          }
        }
      );
  }

  auto control
    ( std::string const& executable
    , Node const& node
    , std::vector<std::string> arguments
    ) -> void
  {
    auto command {std::vector<std::string> {executable}};

    command.insert
      ( std::end (command)
      , std::make_move_iterator (std::begin (arguments))
      , std::make_move_iterator (std::end (arguments))
      );
    command.insert
      ( std::end (command)
      , { fmt::format ("--{}", option::control_path)
        , node.control_path().string()
        , fmt::format ("--{}", option::output)
        , "json"
        }
      );

    run (std::move (command));
  }

  auto help (mcs::util::arguments::View args) -> void
  {
    fmt::print
      ( "Usage: {0} [OPTIONS]\n"
        "Run a tiered-storage workflow across simulated nodes.\n"
        "Required options:\n"
        "  --{1} PATH       Tiered-storage filesystem executable.\n"
        "  --{2} PATH          Control executable.\n"
        "  --{3} PATH          Shared backing directory.\n"
        "  --{4} COUNT           Number of simulated nodes.\n"
        "  --{5} BYTES   Size of each artifact.\n"
        "  --{6} NUMBER           Random seed.\n"
        "  --{7} TYPE            chain or fork-and-join.\n"
        "Graph-specific options:\n"
        "  chain: --{8} COUNT\n"
        "  fork-and-join: --{9} COUNT --{10} N,N,...\n"
        "                 --{11} COUNT\n"
        "Optional settings:\n"
        "  --{12} TYPE          Default StorageHeap. Also Vector,\n"
        "                          Realloc, StorageFiles, StorageSHMEM,\n"
        "                          or StorageVirtual.\n"
        "  --{13} BYTES      Default 1048576.\n"
        "  --{14} <FRACTION>\n"
        "    Probability of same-node placement, between 0 and 1.\n"
        "    Default 0.75.\n"
        "  --{15} <FRACTION>\n"
        "    Fraction of persistent artifacts, between 0 and 1.\n"
        "    Default two-thirds.\n"
        "  --{16} PATH       Parent directory for local node data.\n"
      , args.at (0)
      , option::filesystem
      , option::control
      , option::backing
      , option::nodes
      , option::artifact_size
      , option::seed
      , option::graph
      , option::length
      , option::prefix_length
      , option::branch_lengths
      , option::suffix_length
      , option::content
      , option::block_size
      , option::same_node_probability
      , option::persistent_fraction
      , option::local_base
      );
  }

  [[nodiscard]] auto runner (mcs::util::arguments::View args) -> int
  {
    auto const options {args.from (1UL).parse (schema())};
    auto const content
      { options.value_or
        ( option::content
        , [] (std::string_view value)
          {
            return std::string {value};
          }
        , std::string {"StorageHeap"}
        )
      };

    auto const control_executable
      { std::string {options.at (option::control)}
      };
    auto const backing
      { std::filesystem::absolute
        ( std::filesystem::path {options.at (option::backing)}
        )
      };
    auto const node_count
      { integer<std::size_t> (options.at (option::nodes), option::nodes)
      };
    auto const artifact_size
      { integer<std::size_t>
        ( options.at (option::artifact_size)
        , option::artifact_size
        )
      };
    auto const seed
      { integer<std::uint64_t> (options.at (option::seed), option::seed)
      };
    auto const block_size
      { options.value_or
        ( option::block_size
        , [] (std::string_view value)
          {
            return integer<std::size_t> (value, option::block_size);
          }
        , std::size_t {1024UL * 1024UL}
        )
      };
    auto const same_node_probability
      { options.value_or
        ( option::same_node_probability
        , [] (std::string_view value)
          {
            return fraction (value, option::same_node_probability);
          }
        , 0.75
        )
      };
    auto const persistent_fraction
      { options.value_or
        ( option::persistent_fraction
        , [] (std::string_view value)
          {
            return fraction (value, option::persistent_fraction);
          }
        , 2.0 / 3.0
        )
      };

    auto const graph {generate_graph (options)};
    auto const artifacts
      { mcs::testing::tiered_storage::workflow::artifact::describe
        ( graph
        , artifact_size
        , persistent_fraction
        , seed
        )
      };
    auto const placement
      { mcs::testing::tiered_storage::workflow::placement::generate
        ( graph
        , artifacts
        , node_count
        , same_node_probability
        , seed
        )
      };

    auto const temporary
      { mcs::util::TemporaryDirectory
        { std::filesystem::temp_directory_path()
          / ( "MCSWorkflow-"
              + std::to_string (mcs::util::syscall::getpid())
              + "-" + std::to_string (seed)
            )
        }
      };

    auto const local_base
      { options.value_or
        ( option::local_base
        , [] (std::string_view value)
          {
            return std::filesystem::absolute (std::filesystem::path {value});
          }
        , temporary.path()
        )
      };

    std::filesystem::create_directories (backing);

    auto nodes {std::vector<Node>{}};
    nodes.reserve (node_count);

    std::ranges::for_each
      ( std::views::iota (0UL, node_count)
      , [&] (auto const index)
        {
          nodes.emplace_back
            ( local_base / ("node-" + std::to_string (index))
            , backing
            , std::string {options.at (option::filesystem)}
            , content
            );
        }
      );

    std::ranges::for_each
      ( graph.stages
      , [&] (auto const& stage)
        {
          auto const& node
            { nodes.at (stage.identifier.at (placement.stage_nodes))
            };

          std::ranges::for_each
            ( stage.inputs
            , [&] (auto const identifier)
              {
                auto const& graph_artifact {identifier.at (graph.artifacts)};
                auto const& description {identifier.at (artifacts)};
                auto const path
                  { node.mountpoint() / fmt::format ("artifact-{}", identifier)
                  };

                if (graph_artifact.producers.empty())
                {
                  mcs::testing::tiered_storage::workflow::artifact::write
                    ( path
                    , description
                    , block_size
                    );
                }
                else if (!std::filesystem::exists (path))
                {
                  control
                    ( control_executable
                    , node
                    , std::vector<std::string>
                      { "wait"
                      , "start"
                      , fmt::format ("--{0}", option::path_persistence)
                      , fmt::format
                          ( "{} {}"
                          , path.string()
                          , persistence_name (description.persistence)
                          )
                      , fmt::format ("--{}", option::timeout_milliseconds)
                      , "10000"
                      , fmt::format ("--{}", option::correlation_id)
                      , fmt::format ("stage-{}", stage.identifier)
                      }
                    );
                }

                mcs::testing::tiered_storage::workflow::artifact::validate
                  ( path
                  , description
                  , block_size
                  );

                if (!graph_artifact.producers.empty())
                {
                  control
                    ( control_executable
                    , node
                    , std::vector<std::string>
                      { "artifact"
                      , "evict"
                      , fmt::format ("--{}", option::path)
                      , path.string()
                      }
                    );
                }
              }
            );

          std::ranges::for_each
            ( stage.outputs
            , [&] (auto const identifier)
              {
                auto const& description {identifier.at (artifacts)};
                auto const path
                  { node.mountpoint() / fmt::format ("artifact-{}", identifier)
                  };

                mcs::testing::tiered_storage::workflow::artifact::write
                  ( path
                  , description
                  , block_size
                  );

                control
                  ( control_executable
                  , node
                  , std::vector<std::string>
                    { "artifact"
                    , "produced"
                    , fmt::format ("--{0}", option::path_persistence)
                    , fmt::format
                        ( "{} {}"
                        , path.string()
                        , persistence_name (description.persistence)
                        )
                    }
                  );
              }
            );
        }
      );

    std::ranges::for_each
      ( nodes
      , [&] (auto& node)
        {
          control
            ( control_executable
            , node
            , std::vector<std::string> {"service", "finalize"}
            );
        }
      );

    std::ranges::for_each
      ( artifacts
      , [&] (auto const& description)
        {
          if ( description.persistence.visit
               ( [] (auto const& value) noexcept
                 {
                   return std::is_same_v
                     < std::decay_t<decltype (value)>
                     , mcs::tiered_storage::artifact::persistence::Persistent
                     >;
                 }
               )
             )
          {
            mcs::testing::tiered_storage::workflow::artifact::validate
              ( backing / fmt::format ("artifact-{}", description.identifier)
              , description
              , block_size
              );
          }
        }
      );

    std::ranges::for_each
      ( nodes
      , [] (auto& node)
        {
          node.unmount();
        }
      );

    fmt::print (R"({{"ok":true,"seed":{}}})" "\n", seed);

    return EXIT_SUCCESS;
  }
}

auto main (int argc, char const** argv) noexcept -> int
{
  return mcs::util::main (argc, argv, help, runner);
}
