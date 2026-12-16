#!/usr/bin/env bash
#
# Checks commit messages against Conventional Commits, using commitizen.
#
# The range is the first argument; default is the last commit. CI passes the
# branch range (origin/<base>..HEAD for a pull request, HEAD~1..HEAD for a
# push).
#
# Why a script: `mise run` does not expand shell parameter syntax in a run
# line, so `${VAR:-default}` reached git verbatim. The range resolution needs
# a shell either way.
#
# `cz check` without a range reads a message from stdin and fails — the range
# is not optional.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
cd "$PROJECT_DIR"

# git passes a message file to the commit-msg hook; everywhere else the
# argument is a revision range.
if [[ $# -ge 1 && -f "$1" ]]; then
  uv run cz check --commit-msg-file "$1"
  exit $?
fi

RANGE="${1:-HEAD~1..HEAD}"

# An empty range is not an error: on a fresh clone there may be nothing to
# check. `cz check` exits non-zero with "No commit found with range", which
# would fail the run for no reason.
if ! git rev-list --count "$RANGE" >/dev/null 2>&1; then
  printf 'Error: invalid revision range: %s\n' "$RANGE" >&2
  exit 1
fi

if [[ "$(git rev-list --count "$RANGE")" -eq 0 ]]; then
  printf 'No commits in range %s — nothing to check.\n' "$RANGE"
  exit 0
fi

uv run cz check --rev-range "$RANGE"
