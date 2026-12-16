#!/usr/bin/env bash
#
# Checks that every Markdown file under docs/ has an entry in the nav list of
# zensical.toml — and that every nav entry points at a file that exists.
#
# Why: Zensical does not warn about files missing from nav. A page that exists
# and is linked from index.md is still unreachable through the website's
# navigation, and the strict build stays green. The entry in nav is the
# condition for a page being found.
#
# The reverse direction (nav entry without a file) already breaks the strict
# build, so it is reported here only to name the cause directly.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"
cd "$PROJECT_DIR"

# Both are relative to the project root, as in zensical.toml.
DOCS_DIR="docs"
CONFIG="zensical.toml"

# All Markdown files under docs/, as paths relative to docs/ — the same form
# the nav uses.
doc_paths() {
  find "$DOCS_DIR" -type f -name '*.md' | sed "s|^${DOCS_DIR}/||" | sort
}

# Every path value inside the nav block. Only the right-hand side of `=` is a
# path — the left-hand side is the title, and a title may itself end in `.md`
# (`{ "AGENTS.md" = "agents.md" }`). The block ends at the first `]` in column
# 0; the nested component lists are indented and do not end it early.
nav_paths() {
  sed -n '/^nav = \[/,/^\]$/p' "$CONFIG" |
    grep -oE '= *"[^"]+\.md"' |
    sed -E 's/^= *"//; s/"$//' |
    sort
}

missing=0

# Print each offending path on its own line, indented.
print_list() {
  while IFS= read -r path; do
    printf '  %s\n' "$path"
  done <<<"$1"
}

# In docs/ but not in nav: reachable as a file, invisible in the website.
not_in_nav="$(comm -23 <(doc_paths) <(nav_paths))"
if [[ -n "$not_in_nav" ]]; then
  printf 'Error: pages under %s/ without an entry in nav of %s:\n' \
    "$DOCS_DIR" "$CONFIG" >&2
  print_list "$not_in_nav" >&2
  missing=1
fi

# In nav but not on disk: this also fails the strict build, named here so the
# cause is obvious.
not_on_disk="$(comm -13 <(doc_paths) <(nav_paths))"
if [[ -n "$not_on_disk" ]]; then
  printf 'Error: nav entries in %s without a file under %s/:\n' \
    "$CONFIG" "$DOCS_DIR" >&2
  print_list "$not_on_disk" >&2
  missing=1
fi

if [[ "$missing" -eq 1 ]]; then
  printf '\nAdd the page to nav in %s (see docs/conventions.md).\n' \
    "$CONFIG" >&2
  exit 1
fi

printf 'Every page under %s/ has an entry in nav.\n' "$DOCS_DIR"
