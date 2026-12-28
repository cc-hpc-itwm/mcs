# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

if (CMAKE_CROSSCOMPILING)
  message (FATAL_ERROR
    "Cross-compiling with FUSE requires the SYSTEM provider"
  )
endif()
find_program (MCS_MESON_EXECUTABLE NAMES meson REQUIRED)
find_program (MCS_NINJA_EXECUTABLE NAMES ninja ninja-build REQUIRED)

include (FetchContent)
include (ExternalProject)

FetchContent_Declare (fuse3
  GIT_REPOSITORY https://github.com/libfuse/libfuse.git
  GIT_TAG        fuse-${MCS_FUSE_VERSION}
  GIT_SHALLOW    TRUE
  SOURCE_DIR     "${CMAKE_BINARY_DIR}/3rdparty/fuse3/source"
)
FetchContent_MakeAvailable (fuse3)

set (build_directory "${CMAKE_CURRENT_BINARY_DIR}/meson")
set (staging "${CMAKE_CURRENT_BINARY_DIR}/staging")
set (headers "${staging}${CMAKE_INSTALL_FULL_INCLUDEDIR}/fuse3")
set (archive "${staging}${CMAKE_INSTALL_FULL_LIBDIR}/libfuse3.a")

# A static archive linked into a shared object must not export versioned
# libfuse symbols that require the upstream shared library's version script.
set (meson_options
  "--prefix=${CMAKE_INSTALL_PREFIX}"
  "--bindir=${CMAKE_INSTALL_BINDIR}"
  "--includedir=${CMAKE_INSTALL_INCLUDEDIR}"
  "--libdir=${CMAKE_INSTALL_LIBDIR}"
  --buildtype=release
  -Ddefault_library=static
  -Db_staticpic=true
  -Ddisable-libc-symbol-version=true
  -Denable-io-uring=false
  -Dexamples=false
  -Dtests=false
  -Duseroot=false
  -Dutils=false
)
# The external install step stages the public interface for compilation.
ExternalProject_Add (mcs_build_fuse3
  SOURCE_DIR "${fuse3_SOURCE_DIR}"
  BINARY_DIR "${build_directory}"
  CONFIGURE_COMMAND "${CMAKE_COMMAND}" -E env
    "CC=\"${CMAKE_C_COMPILER}\" ${CMAKE_C_COMPILER_ARG1}"
    "NINJA=${MCS_NINJA_EXECUTABLE}"
    "${MCS_MESON_EXECUTABLE}" setup --backend=ninja ${meson_options}
    <BINARY_DIR> <SOURCE_DIR>
    COMMAND "${MCS_MESON_EXECUTABLE}" configure ${meson_options} <BINARY_DIR>
    COMMAND "${CMAKE_COMMAND}" -E rm -rf "${staging}"
  BUILD_COMMAND "${MCS_NINJA_EXECUTABLE}" -C <BINARY_DIR>
  BUILD_ALWAYS TRUE
  INSTALL_COMMAND "${MCS_MESON_EXECUTABLE}" install -C <BINARY_DIR>
    --no-rebuild --only-changed --destdir "${staging}"
  INSTALL_BYPRODUCTS "${archive}" "${headers}/libfuse_config.h"
)

add_library (mcs_bundled_fuse3 STATIC IMPORTED)
set_target_properties (mcs_bundled_fuse3 PROPERTIES IMPORTED_LOCATION
  "${archive}"
)
add_dependencies (mcs_bundled_fuse3 mcs_build_fuse3)

set (installed_archive "${CMAKE_INSTALL_LIBDIR}/libfuse3.a")
if (NOT IS_ABSOLUTE "${installed_archive}")
  set (installed_archive "$<INSTALL_PREFIX>/${installed_archive}")
endif()
target_include_directories (fuse3 SYSTEM INTERFACE
  "$<BUILD_INTERFACE:${headers}>"
  "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/fuse3>"
)
target_link_libraries (fuse3 INTERFACE
  "$<BUILD_INTERFACE:mcs_bundled_fuse3>"
  "$<INSTALL_INTERFACE:${installed_archive}>"
  Threads::Threads ${CMAKE_DL_LIBS} rt
)

if (MCS_INSTALL_SDK AND MCS_FUSE_STORAGE)
  # Meson uses the configured prefix and inherits the installer's DESTDIR.
  string (CONFIGURE [[
execute_process (
  COMMAND [==[@MCS_MESON_EXECUTABLE@]==] install --no-rebuild
    -C [==[@build_directory@]==]
  COMMAND_ERROR_IS_FATAL ANY
)
]] install_fuse3 @ONLY)
  install (CODE "${install_fuse3}")
  mcs_record_install_file ("${CMAKE_INSTALL_LIBDIR}/libfuse3.a")
  mcs_record_install_file ("${CMAKE_INSTALL_LIBDIR}/pkgconfig/fuse3.pc")
  mcs_record_install_directory ("${CMAKE_INSTALL_INCLUDEDIR}/fuse3")
endif()
