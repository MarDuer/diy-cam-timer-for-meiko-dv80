#!/usr/bin/env bash
#
# Checks that every script under scripts/ is executable.
#
# Why: shellcheck and `bash -n` read a script and never run it, so a missing
# execution bit passes every check and only surfaces when someone runs the
# script — typically from the mise `enter` hook or a git hook, where it is
# easy to miss. That happened with install-hooks.sh.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
cd "$PROJECT_DIR"

not_executable=""

for script in scripts/*.sh; do
  [[ -f "$script" ]] || continue
  [[ -x "$script" ]] || not_executable+="  $script\n"
done

if [[ -n "$not_executable" ]]; then
  printf 'Error: scripts without the execution bit:\n' >&2
  printf '%b' "$not_executable" >&2
  printf '\nFix: chmod +x scripts/*.sh\n' >&2
  exit 1
fi

printf 'Every script under scripts/ is executable.\n'
