# Copyright (C) 2023-2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

include ("${PROJECT_SOURCE_DIR}/test/cmake/ConfigureTestScript.cmake")

foreach (name IN ITEMS provider tcp_provider create remove cat write)
  string (TOUPPER "${name}" upper)
  set (MCS_TEST_SHARE_SERVICE_BIN_${upper}
    "$<TARGET_FILE:mcs_share_service_${name}>"
  )
endforeach()
set (MCS_TEST_SHARE_SERVICE_TESTCASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
set (TESTING_BASH_DIRECTORY "${PROJECT_SOURCE_DIR}/testing/bash")

mcs_configure_test_script (test.generic.sh generic_share_service_test_script)

add_test (
  NAME mcs_share_service_test_generic_create_cat_write_remove
  COMMAND "${generic_share_service_test_script}" create_cat_write_remove
)

mcs_configure_test_script (test.tcp_provider.sh tcp_provider_test_script)

add_test (
  NAME mcs_share_service_test_tcp_provider_create_cat_write_remove
  COMMAND "${tcp_provider_test_script}" create_cat_write_remove
)

add_executable (mcs_test_share_service_shmem_client
  shmem_client.cpp
)
target_link_libraries (mcs_test_share_service_shmem_client
  PRIVATE GTest::gtest_main
  PRIVATE mcs_testing
)
gtest_discover_tests (mcs_test_share_service_shmem_client)

add_executable (mcs_test_share_service_shmem_compat_data
  shmem_compat/generate.cpp
)
target_link_libraries (mcs_test_share_service_shmem_compat_data
  PRIVATE mcs_testing
)

include (CheckCXXCompilerFlag)
set (shmem_compat_compile_options "")
foreach (flag IN ITEMS -Wall -Wextra -Werror -pedantic-errors)
  string (MAKE_C_IDENTIFIER
    "CXX_COMPILER_SUPPORTS_${flag}" compiler_supports_flag
  )
  check_cxx_compiler_flag ("${flag}" ${compiler_supports_flag})
  if (${compiler_supports_flag})
    list (APPEND shmem_compat_compile_options "${flag}")
  endif()
endforeach()

foreach (standard IN ITEMS 11 14 20)
  if (standard EQUAL 11)
    set (expected_cxx 201103L)
  elseif (standard EQUAL 14)
    set (expected_cxx 201402L)
  else()
    set (expected_cxx 202002L)
  endif()

  foreach (role IN ITEMS producer consumer)
    set (role_target
      "mcs_test_share_service_shmem_${role}_cxx${standard}"
    )
    set (object_target "${role_target}_object")
    add_library (${object_target} OBJECT
      "shmem_compat/${role}.cpp"
    )
    set_target_properties (${object_target} PROPERTIES
      CXX_STANDARD ${standard}
      CXX_STANDARD_REQUIRED ON
      CXX_EXTENSIONS OFF
    )
    target_compile_definitions (${object_target} PRIVATE
      "MCS_SHMEM_EXPECTED_CXX=${expected_cxx}"
    )
    target_compile_options (${object_target} PRIVATE
      ${shmem_compat_compile_options}
    )
    target_include_directories (${object_target} PRIVATE
      "${PROJECT_SOURCE_DIR}/include"
    )
    add_executable (${role_target}
      "shmem_compat/${role}_main.cpp"
      "$<TARGET_OBJECTS:${object_target}>"
    )
    target_link_libraries (${role_target} PRIVATE mcs)
  endforeach()
endforeach()

set (provider_target mcs_test_share_service_shmem_compat_provider)
add_executable (${provider_target} shmem_compat/provider.cpp)
target_link_libraries (${provider_target} PRIVATE mcs)

set (remove_target mcs_test_share_service_shmem_compat_remove)
add_executable (${remove_target} shmem_compat/remove.cpp)
target_link_libraries (${remove_target} PRIVATE mcs)

foreach (producer_standard IN ITEMS 11 14 20)
  foreach (consumer_standard IN ITEMS 11 14 20)

    string (CONCAT test_name
      "mcs_share_service_shmem_compat_cxx"
      "${producer_standard}_cxx${consumer_standard}"
    )
    set (producer_target
      "mcs_test_share_service_shmem_producer_cxx${producer_standard}"
    )
    set (consumer_target
      "mcs_test_share_service_shmem_consumer_cxx${consumer_standard}"
    )

    add_test (NAME ${test_name}
      COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/shmem_compat.sh"
        "$<TARGET_FILE:${provider_target}>"
        "$<TARGET_FILE:${producer_target}>"
        "$<TARGET_FILE:${consumer_target}>"
        "$<TARGET_FILE:${remove_target}>"
        "$<TARGET_FILE:mcs_test_share_service_shmem_compat_data>"
        "${test_name}"
        "${TESTING_BASH_DIRECTORY}"
    )
    set_tests_properties (${test_name} PROPERTIES TIMEOUT 90)

  endforeach()
endforeach()
