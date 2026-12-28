# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_link_libraries (mcs
  PUBLIC asio
  PUBLIC fmt
  PUBLIC Threads::Threads
)
target_sources (mcs PRIVATE
  Configuration.cpp
  Error.cpp
  Service.cpp
  artifact/Path.cpp
  artifact/Persistence.cpp
  artifact/State.cpp
  configuration/Backing.cpp
  configuration/Mountpoint.cpp
  configuration/backing/PollInterval.cpp
  configuration/transfer/BufferSize.cpp
  configuration/work_queue/Capacity.cpp
  configuration/work_queue/NumberOfThreads.cpp
  control/Error.cpp
  control/Path.cpp
  control/detail/Handler.cpp
  control/detail/command/artifact/Evict.cpp
  control/detail/command/artifact/Forget.cpp
  control/detail/command/artifact/Produced.cpp
  control/detail/command/artifact/Status.cpp
  control/detail/command/wait/Cancel.cpp
  control/detail/command/wait/Start.cpp
  control/error/ProtocolVersionMismatch.cpp
  control/protocol/Version.cpp
  expected_file_type_name.cpp
  is_valid_utf8.cpp
  require_pairwise_disjoint_paths.cpp
  service/Artifacts.cpp
  service/Paths.cpp
  service/Result.cpp
  service/Results.cpp
  service/batch/error/MustNotBeEmpty.cpp
  service/batch/error/MustNotContainDuplicates.cpp
  service/error/Categories.cpp
  service/error/Diagnostic.cpp
  service/error/conflict/Artifact.cpp
  service/error/conflict/Exists.cpp
  service/error/diagnostic/Code.cpp
  service/error/diagnostic/Native.cpp
  service/error/diagnostic/Text.cpp
  service/error/failed/Export.cpp
  service/error/failed/IO.cpp
  service/error/failed/Unbacked.cpp
  service/error/failed/Unexpected.cpp
  service/error/failed/io/Close.cpp
  service/error/failed/io/Read.cpp
  service/error/failed/io/Remove.cpp
  service/error/failed/io/Write.cpp
  service/error/invalid/Argument.cpp
  service/error/invalid/Validation.cpp
  service/error/invalid/validation/File.cpp
  service/error/invalid/validation/FileTypeMismatch.cpp
  service/error/invalid/validation/Links.cpp
  service/error/invalid/validation/Violation.cpp
  service/error/unavailable/Aborted.cpp
  service/error/unavailable/Artifact.cpp
  service/error/unavailable/Backing.cpp
  service/error/unavailable/Cancelled.cpp
  service/error/unavailable/Closed.cpp
  service/error/unavailable/Persistence.cpp
  service/error/unavailable/Transition.cpp
  service/error/unavailable/Unknown.cpp
  service/wait/CorrelationID.cpp
  service/wait/ID.cpp
  service/wait/Status.cpp
  service/result/Conflict.cpp
  service/result/Failed.cpp
  service/result/Invalid.cpp
  service/result/Status.cpp
  service/result/Unavailable.cpp
  service/result/detail/ErrorName.cpp
)
