# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_include_directories (mcs PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries (mcs
  PUBLIC asio
  PUBLIC fmt
  PUBLIC Threads::Threads
  PUBLIC ${CMAKE_DL_LIBS}
)
target_sources (mcs PRIVATE
  divru.cpp
  ASIO/Connectable.cpp
  ASIO/SetSocketOptions.cpp
  FMT/write_file.cpp
  FMT/STD/FILESYSTEM/Path.cpp
  buffer/Bytes.cpp
  command_line/arguments/Base.cpp
  command_line/arguments/Owned.cpp
  command_line/command_line/Parsed.cpp
  command_line/command_line/Schema.cpp
  concurrency/queue/FIFO.cpp
  concurrency/queue/Fast.cpp
  daemon/daemon.cpp
  dynamic_linking/DLHandle.cpp
  filesystem/AbsolutePath.cpp
  filesystem/NonExistingPath.cpp
  filesystem/OpenFile.cpp
  filesystem/TemporaryDirectory.cpp
  filesystem/TemporaryFile.cpp
  filesystem/are_pairwise_disjoint.cpp
  filesystem/fopen.cpp
  filesystem/read_file.cpp
  filesystem/touch.cpp
  filesystem/Copy/Copy.cpp
  ranges/select.cpp
  read/ParseError.cpp
  read/split_at_last_whitespace.cpp
  string/string.cpp
  syscall/Error.cpp
  syscall/syscall/access.cpp
  syscall/syscall/close.cpp
  syscall/syscall/copy_file_range.cpp
  syscall/syscall/copy_file_range_with_fallback_to_sendfile.cpp
  syscall/syscall/dlclose.cpp
  syscall/syscall/dlerror.cpp
  syscall/syscall/dlopen.cpp
  syscall/syscall/dlsym.cpp
  syscall/syscall/dup.cpp
  syscall/syscall/dup2.cpp
  syscall/syscall/fchmod.cpp
  syscall/syscall/fflush.cpp
  syscall/syscall/fileno.cpp
  syscall/syscall/fork.cpp
  syscall/syscall/fstat.cpp
  syscall/syscall/fstatat.cpp
  syscall/syscall/ftruncate.cpp
  syscall/syscall/getegid.cpp
  syscall/syscall/geteuid.cpp
  syscall/syscall/getgid.cpp
  syscall/syscall/getpid.cpp
  syscall/syscall/getrandom.cpp
  syscall/syscall/getuid.cpp
  syscall/syscall/getxattr.cpp
  syscall/syscall/hostname.cpp
  syscall/syscall/ioctl.cpp
  syscall/syscall/linkat.cpp
  syscall/syscall/lseek.cpp
  syscall/syscall/lstat.cpp
  syscall/syscall/mkdirat.cpp
  syscall/syscall/mlock.cpp
  syscall/syscall/mmap.cpp
  syscall/syscall/munlock.cpp
  syscall/syscall/munmap.cpp
  syscall/syscall/open.cpp
  syscall/syscall/openat.cpp
  syscall/syscall/pipe.cpp
  syscall/syscall/pwrite.cpp
  syscall/syscall/raise.cpp
  syscall/syscall/read.cpp
  syscall/syscall/read_retrying_on_interrupt.cpp
  syscall/syscall/realloc.cpp
  syscall/syscall/renameat.cpp
  syscall/syscall/renameat2.cpp
  syscall/syscall/sendfile.cpp
  syscall/syscall/setsid.cpp
  syscall/syscall/shm_open.cpp
  syscall/syscall/shm_unlink.cpp
  syscall/syscall/statfs.cpp
  syscall/syscall/statx.cpp
  syscall/syscall/strdup.cpp
  syscall/syscall/sysconf.cpp
  syscall/syscall/unlinkat.cpp
  syscall/syscall/write.cpp
  syscall/syscall/write_retrying_on_interrupt.cpp
  try_make_steady_clock_deadline.cpp
)
