# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_link_libraries (mcs
  PUBLIC asio
  PUBLIC fmt
  PUBLIC Threads::Threads
)
target_sources (mcs PRIVATE
  ScopedIOContext.cpp
  ScopedRunningIOContext.cpp
  detail/Buffer.cpp
  detail/Completion.cpp
  detail/ResultOrError.cpp
  error/Completion.cpp
  error/HandlerException.cpp
  error/HandshakeFailed.cpp
  error/internal/UnknownCommand.cpp
  multi_client/Errors.cpp
  multi_client/ParallelCallsLimit.cpp
  multi_client/detail/CallID.cpp
  multi_client/detail/ClientObserver.cpp
  multi_client/detail/Counters.cpp
)
