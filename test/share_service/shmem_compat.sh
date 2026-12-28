#!/usr/bin/env bash
# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

set -euo pipefail

MCS_TEST_SHMEM_COMPAT_BIN_PROVIDER=$1
MCS_TEST_SHMEM_COMPAT_BIN_PRODUCER=$2
MCS_TEST_SHMEM_COMPAT_BIN_CONSUMER=$3
MCS_TEST_SHMEM_COMPAT_BIN_REMOVE=$4
MCS_TEST_SHMEM_COMPAT_BIN_GENERATOR=$5
MCS_TEST_SHMEM_COMPAT_TEST_NAME=$6
TESTING_BASH_DIRECTORY=$7

MCS_TEST_SHMEM_COMPAT_TEMP_DIRECTORY="$(mktemp -d "${TMPDIR:-/tmp}/mcs-shmem.XXXXXX")"
MCS_TEST_SHMEM_COMPAT_SOCKET="${MCS_TEST_SHMEM_COMPAT_TEMP_DIRECTORY}/socket"
MCS_TEST_SHMEM_COMPAT_SERVICE_DIRECTORY="${MCS_TEST_SHMEM_COMPAT_TEMP_DIRECTORY}/service"
MCS_TEST_SHMEM_COMPAT_METADATA="${MCS_TEST_SHMEM_COMPAT_TEMP_DIRECTORY}/metadata"
MCS_TEST_SHMEM_COMPAT_PAYLOAD="${MCS_TEST_SHMEM_COMPAT_TEMP_DIRECTORY}/payload"
MCS_TEST_SHMEM_COMPAT_DESCRIPTION="${MCS_TEST_SHMEM_COMPAT_TEMP_DIRECTORY}/description"
MCS_TEST_SHMEM_COMPAT_PROVIDER_LOG="${MCS_TEST_SHMEM_COMPAT_TEMP_DIRECTORY}/provider.log"
MCS_TEST_SHMEM_COMPAT_PROVIDER_PID_FILE="${MCS_TEST_SHMEM_COMPAT_SERVICE_DIRECTORY}/PID"
MCS_TEST_SHMEM_COMPAT_PROVIDER_PID=""
MCS_TEST_SHMEM_COMPAT_SEGMENT_REMOVED=false

source "${TESTING_BASH_DIRECTORY}/wait"

provider_stopped()
{
  ! kill -0 "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID}" 2>/dev/null
}

cleanup()
{
  local MCS_TEST_SHMEM_COMPAT_EXIT_STATUS=$?

  trap - EXIT INT TERM

  if [[ -z "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID}"
     && -s "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID_FILE}"
     ]]
  then
    MCS_TEST_SHMEM_COMPAT_PROVIDER_PID="$(<"${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID_FILE}")"
  fi

  if [[ -n "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID}"
     && "${MCS_TEST_SHMEM_COMPAT_SEGMENT_REMOVED}" == false
     && -s "${MCS_TEST_SHMEM_COMPAT_DESCRIPTION}"
     ]]
  then
    if ! timeout -k 2 10                       \
        "${MCS_TEST_SHMEM_COMPAT_BIN_REMOVE}"  \
        "${MCS_TEST_SHMEM_COMPAT_SOCKET}"      \
        "${MCS_TEST_SHMEM_COMPAT_DESCRIPTION}"
    then
      printf 'Failed to remove the shared segment during cleanup\n' >&2

      MCS_TEST_SHMEM_COMPAT_EXIT_STATUS=1
    fi
  fi

  if [[ -n "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID}"
     && -e "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID_FILE}"
     ]]
  then

    kill -TERM "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID}" 2>/dev/null || true

    if ! wait --recoverable 10 provider_stopped
    then
      printf 'Provider did not stop after SIGTERM\n' >&2

      kill -KILL "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID}" 2>/dev/null || true

      if ! wait --recoverable 10 provider_stopped
      then
        printf 'Provider did not stop after SIGKILL\n' >&2

        MCS_TEST_SHMEM_COMPAT_EXIT_STATUS=1
      fi
    fi
  fi

  if [[ "${MCS_TEST_SHMEM_COMPAT_EXIT_STATUS}" -ne 0 ]]
  then
    if [[ -s "${MCS_TEST_SHMEM_COMPAT_METADATA}" ]]
    then
      printf 'Random test data:\n' >&2
      cat "${MCS_TEST_SHMEM_COMPAT_METADATA}" >&2
      printf 'To replay, fix the seed in testing/src/random/seed.cpp,\n' >&2
      printf 'rebuild the data generator, and rerun %s.\n' "${MCS_TEST_SHMEM_COMPAT_TEST_NAME}" >&2
    fi

    if [[ -s "${MCS_TEST_SHMEM_COMPAT_PROVIDER_LOG}" ]]
    then
      printf 'Provider output:\n' >&2
      cat "${MCS_TEST_SHMEM_COMPAT_PROVIDER_LOG}" >&2
    fi
  fi

  rm -rf "${MCS_TEST_SHMEM_COMPAT_TEMP_DIRECTORY}"

  exit "${MCS_TEST_SHMEM_COMPAT_EXIT_STATUS}"
}
trap cleanup EXIT

if ! "${MCS_TEST_SHMEM_COMPAT_BIN_GENERATOR}" \
    "${MCS_TEST_SHMEM_COMPAT_METADATA}" "${MCS_TEST_SHMEM_COMPAT_PAYLOAD}"
then
  printf 'Random test-data generation failed\n' >&2

  exit 1
fi

MCS_TEST_SHMEM_COMPAT_PREFIX="mcs-shmem-compat-${MCS_TEST_SHMEM_COMPAT_TEST_NAME}-$$"

if ! timeout -k 2 20                              \
    "${MCS_TEST_SHMEM_COMPAT_BIN_PROVIDER}"       \
    "${MCS_TEST_SHMEM_COMPAT_SOCKET}"             \
    "${MCS_TEST_SHMEM_COMPAT_SERVICE_DIRECTORY}"  \
    >"${MCS_TEST_SHMEM_COMPAT_PROVIDER_LOG}" 2>&1
then
  printf 'Provider startup failed\n' >&2

  exit 1
fi

if [[ ! -s "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID_FILE}" ]]
then
  printf 'Provider reported ready without a PID file\n' >&2

  exit 1
fi

MCS_TEST_SHMEM_COMPAT_PROVIDER_PID="$(
  <"${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID_FILE}"
)"

if [[ ! "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID}" =~ ^[0-9]+$ ]]
then
  printf 'Invalid provider PID: %s\n' \
    "${MCS_TEST_SHMEM_COMPAT_PROVIDER_PID}" >&2

  exit 1
fi

if ! timeout -k 2 20                        \
    "${MCS_TEST_SHMEM_COMPAT_BIN_PRODUCER}" \
    "${MCS_TEST_SHMEM_COMPAT_SOCKET}"       \
    "${MCS_TEST_SHMEM_COMPAT_PREFIX}"       \
    "${MCS_TEST_SHMEM_COMPAT_PAYLOAD}"      \
    "${MCS_TEST_SHMEM_COMPAT_DESCRIPTION}"
then
  printf 'Producer failed\n' >&2

  exit 1
fi

if ! timeout -k 2 20                        \
    "${MCS_TEST_SHMEM_COMPAT_BIN_CONSUMER}" \
    "${MCS_TEST_SHMEM_COMPAT_SOCKET}"       \
    "${MCS_TEST_SHMEM_COMPAT_DESCRIPTION}"  \
    "${MCS_TEST_SHMEM_COMPAT_PAYLOAD}"
then
  printf 'Consumer failed\n' >&2

  exit 1
fi

if ! timeout -k 2 10                       \
    "${MCS_TEST_SHMEM_COMPAT_BIN_REMOVE}"  \
    "${MCS_TEST_SHMEM_COMPAT_SOCKET}"      \
    "${MCS_TEST_SHMEM_COMPAT_DESCRIPTION}"
then
  printf 'Segment removal failed\n' >&2

  exit 1
fi

MCS_TEST_SHMEM_COMPAT_SEGMENT_REMOVED=true
