#!/usr/bin/env bash
#
# Checks that mise.toml.example and mise.toml define the same tasks and tools.
# CI uses the template, while local runs use the real file — if the two drift
# apart, CI checks something different from what the developer runs.
#
# Only the structure is compared (section names and assignments), not the
# comments: the template explains placeholders, the real file does not.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
cd "$PROJECT_DIR"

# Compare tools and tasks only; strip comments and blank lines first.
normalize() {
  sed -n '/^\[tools\]/,$p' "$1" |
    grep -vE '^\s*#' |
    sed -E 's/[[:space:]]+$//' |
    sed '/^$/d'
}

if ! diff -u <(normalize mise.toml) <(normalize mise.toml.example); then
  printf '\nError: mise.toml.example does not match mise.toml.\n' >&2
  printf 'Regenerate the template from the real file and adjust the comments.\n' >&2
  exit 1
fi

printf 'mise.toml.example is up to date.\n'
