# Copyright (C) 2026 Fraunhofer ITWM
# License: https://raw.githubusercontent.com/cc-hpc-itwm/mcs/main/LICENSE

set -euo pipefail
trap 'status=$?; printf "Control help check failed at line %s (%s): %s\n" \
  "$LINENO" "$status" "$BASH_COMMAND" >&2
  printf "Top-level help:\n%s\nCommand help:\n%s\n" \
    "${top_level_help-}" "${command_help-}" >&2' ERR

frontend="${1}"
top_level_help="$("${frontend}" --help --invalid extra)"
grep -q "mcs_tiered_storage_control GROUP COMMAND" <<< "${top_level_help}"

command_help="$("${frontend}" artifact produced --invalid --help extra)"
grep -q "mcs_tiered_storage_control artifact produced OPTIONS" \
  <<< "${command_help}"
grep -q -- "--path-persistence 'PATH SPAN'" <<< "${command_help}"
grep -q -- "--retry" <<< "${command_help}"

command_help="$("${frontend}" wait start --help)"
grep -q -- "--correlation-id ID" <<< "${command_help}"
command_help="$("${frontend}" wait list --help)"
grep -q "mcs_tiered_storage_control wait list OPTIONS" <<< "${command_help}"
command_help="$("${frontend}" wait cancel --help)"
grep -q -- "--wait-id ID" <<< "${command_help}"

if diagnostic="$("${frontend}" produced 2>&1)"
then
  printf 'the obsolete flat command was accepted\n' >&2
  exit 1
fi
grep -q 'unknown or missing command' <<< "${diagnostic}"
