# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

target_sources (mcs_testing PRIVATE
  _exit.cpp
  eventfd.cpp
  execvp.cpp
  getrlimit.cpp
  kill.cpp
  setrlimit.cpp
  sigaction.cpp
  sigemptyset.cpp
  waitpid.cpp
  waitpid_retrying_on_interrupt.cpp
)
