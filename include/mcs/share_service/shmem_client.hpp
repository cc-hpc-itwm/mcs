// Copyright (C) 2023-2026 Fraunhofer ITWM
// License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

#pragma once

// C++11 interface with stable ABI to an mcs_share_service Client that
// uses the SHMEM memory backend.

// Note on error handling: All functions are 'noexcept' in order to
// guarantee ABI stability. All returned objects have two observers:
//
//   ok() const noexcept -> bool
//   error() const noexcept -> char const*
//
// Objects are only valid of 'ok() == true'. In this case to call
// 'error()' is undefined behavior. All other members functions are ok
// to call.
//
// If, however, 'ok() == false' then to call 'error()' returns a
// textual representation of the error that prevented the construction
// to succeed. To call any other member function is undefined
// behavior.
//
// To summarize:
//
// To call 'ok()' is always defined behavior. To call other functions
// might be undefined, depending on the return value of 'ok()':
//
//     return value of 'ok()'  call 'error()'  call other member function
//     ----------------------  --------------  --------------------------
//       true                    undefined       ok
//       false                   ok              undefined
//
// EXAMPLE:
//
//     auto const mspan {client.attach_mutable (chunk)};
//     if (!mspan.ok())
//     {
//       throw std::runtime_error {mspan.error()};
//     }
//     auto span {std::span { mcs::util::cast<int*> (mspan.data())
//                          , mspan.size() / sizeof (int)
//                          }
//               };

// For examples see test/mcs/share_service/shmem_client.cpp

#include <cstdint>

// NOLINTNEXTLINE (modernize-concat-nested-namespaces), it is C++11
namespace mcs
{
  namespace share_service
  {
    struct shmem_client
    {
      struct NumberOfThreads
      {
        explicit NumberOfThreads (std::uint32_t) noexcept;

        NumberOfThreads (NumberOfThreads const&) = delete;
        auto operator= (NumberOfThreads const&) -> NumberOfThreads& = delete;
        NumberOfThreads (NumberOfThreads&&) noexcept;
        auto operator= (NumberOfThreads&&) noexcept -> NumberOfThreads&;
        ~NumberOfThreads() noexcept;

        struct Implementation;
        Implementation* _implementation {nullptr};

#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        NumberOfThreads (Implementation*) noexcept;
      };

      struct Size
      {
        explicit Size (std::uint64_t) noexcept;

        Size (Size const&) = delete;
        auto operator= (Size const&) -> Size& = delete;
        Size (Size&&) noexcept;
        auto operator= (Size&&) noexcept -> Size&;
        ~Size() noexcept;

        struct Implementation;
        Implementation* _implementation {nullptr};

#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        Size (Implementation*) noexcept;
      };

      struct Chunk
      {
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto ok() const noexcept -> bool;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto error() const noexcept -> char const*;

        // de/serialization
        using Text = char const*;
        using TextSize = std::uint64_t;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto text() const noexcept -> Text;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto text_size() const noexcept -> TextSize;
        explicit Chunk (Text, TextSize) noexcept;

        Chunk (Chunk const&) = delete;
        auto operator= (Chunk const&) -> Chunk& = delete;
        Chunk (Chunk&&) noexcept;
        auto operator= (Chunk&&) noexcept -> Chunk&;
        ~Chunk() noexcept;

        struct Implementation;
        Implementation* _implementation {nullptr};

#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        Chunk (Implementation*) noexcept;
      };

      struct MutableSpan
      {
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto ok() const noexcept -> bool;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto error() const noexcept -> char const*;

        // mutable access
        using Data = void*;
        using DataSize = std::uint64_t;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto data() const noexcept -> Data;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto size() const noexcept -> DataSize;

        MutableSpan (MutableSpan const&) = delete;
        auto operator= (MutableSpan const&) -> MutableSpan& = delete;
        MutableSpan (MutableSpan&&) noexcept;
        auto operator= (MutableSpan&&) noexcept -> MutableSpan&;
        ~MutableSpan() noexcept;

        struct Implementation;
        Implementation* _implementation {nullptr};

#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        MutableSpan (Implementation*) noexcept;
      };

      struct ConstSpan
      {
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto ok() const noexcept -> bool;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto error() const noexcept -> char const*;

        // const access
        using Data = void const*;
        using DataSize = std::uint64_t;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto data() const noexcept -> Data;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto size() const noexcept -> DataSize;

        ConstSpan (ConstSpan const&) = delete;
        auto operator= (ConstSpan const&) -> ConstSpan& = delete;
        ConstSpan (ConstSpan&&) noexcept;
        auto operator= (ConstSpan&&) noexcept -> ConstSpan&;
        ~ConstSpan() noexcept;

        struct Implementation;
        Implementation* _implementation {nullptr};

#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        ConstSpan (Implementation*) noexcept;
      };

      struct Void
      {
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto ok() const noexcept -> bool;
#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        auto error() const noexcept -> char const*;

        Void (Void const&) = delete;
        auto operator= (Void const&) -> Void& = delete;
        Void (Void&&) noexcept;
        auto operator= (Void&&) noexcept -> Void&;
        ~Void() noexcept;

        struct Implementation;
        Implementation* _implementation {nullptr};

#if (__cplusplus >= 201703L)
        [[nodiscard]]
#endif
        Void (Implementation*) noexcept;
      };

#if (__cplusplus >= 201703L)
      [[nodiscard]]
#endif
      auto ok() const noexcept -> bool;
#if (__cplusplus >= 201703L)
      [[nodiscard]]
#endif
      auto error() const noexcept -> char const*;

      // Returns: A new chunk.
      using Prefix = char const*;
      using AccessMode = std::uint32_t;
      using MLOCKed = bool;
#if (__cplusplus >= 201703L)
      [[nodiscard]]
#endif
      auto create
        ( Size
        , Prefix
        , AccessMode = 00400 | 00200 // S_IRUSR | S_IWUSR
        , MLOCKed = false
        ) const noexcept -> Chunk;

      // Returns: A mutable span to access the chunk data.
      // Expects: chunk.ok()
#if (__cplusplus >= 201703L)
      [[nodiscard]]
#endif
      auto attach_mutable (Chunk const&) const noexcept -> MutableSpan;

      // Returns: A const span to access the chunk data.
      // Expects: chunk.ok()
#if (__cplusplus >= 201703L)
      [[nodiscard]]
#endif
      auto attach_const (Chunk const&) const noexcept -> ConstSpan;

      // Removes the chunk data.
      // Expects: chunk.ok()
#if (__cplusplus >= 201703L)
      [[nodiscard]]
#endif
      auto remove (Chunk const&) const noexcept -> Void;

      shmem_client (shmem_client const&) = delete;
      auto operator= (shmem_client const&) -> shmem_client& = delete;
      shmem_client (shmem_client&&) noexcept;
      auto operator= (shmem_client&&) noexcept -> shmem_client&;
      ~shmem_client() noexcept;

      struct Implementation;
      Implementation* _implementation {nullptr};

#if (__cplusplus >= 201703L)
      [[nodiscard]]
#endif
      shmem_client (Implementation*) noexcept;
    };

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_local_stream_client
      ( shmem_client::NumberOfThreads
      , char const* socket
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_local_stream_client
      ( shmem_client::NumberOfThreads
      , char const* socket
      , std::int32_t signal
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_local_stream_client
      ( shmem_client::NumberOfThreads
      , char const* socket
      , std::int32_t signal1
      , std::int32_t signal2
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_local_stream_client
      ( shmem_client::NumberOfThreads
      , char const* socket
      , std::int32_t signal1
      , std::int32_t signal2
      , std::int32_t signal3
      ) noexcept -> shmem_client
      ;

    struct TCPVersion
    {
      struct V4{};
      struct V6{};
    };

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_tcp_client
      ( shmem_client::NumberOfThreads
      , TCPVersion::V4
      , std::uint16_t port
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_tcp_client
      ( shmem_client::NumberOfThreads
      , TCPVersion::V6
      , std::uint16_t port
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_tcp_client
      ( shmem_client::NumberOfThreads
      , TCPVersion::V4
      , std::uint16_t port
      , std::int32_t signal
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_tcp_client
      ( shmem_client::NumberOfThreads
      , TCPVersion::V6
      , std::uint16_t port
      , std::int32_t signal
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_tcp_client
      ( shmem_client::NumberOfThreads
      , TCPVersion::V4
      , std::uint16_t port
      , std::int32_t signal1
      , std::int32_t signal2
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_tcp_client
      ( shmem_client::NumberOfThreads
      , TCPVersion::V6
      , std::uint16_t port
      , std::int32_t signal1
      , std::int32_t signal2
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_tcp_client
      ( shmem_client::NumberOfThreads
      , TCPVersion::V4
      , std::uint16_t port
      , std::int32_t signal1
      , std::int32_t signal2
      , std::int32_t signal3
      ) noexcept -> shmem_client
      ;

#if (__cplusplus >= 201703L)
    [[nodiscard]]
#endif
    auto make_shmem_tcp_client
      ( shmem_client::NumberOfThreads
      , TCPVersion::V6
      , std::uint16_t port
      , std::int32_t signal1
      , std::int32_t signal2
      , std::int32_t signal3
      ) noexcept -> shmem_client
      ;
  }
}
