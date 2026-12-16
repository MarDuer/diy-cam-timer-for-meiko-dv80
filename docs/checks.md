# Checks and formatting

[← Back to overview](index.md)

Code, documentation and shell scripts are checked automatically. That runs
locally through mise and in CI through GitHub Actions, with the same tools and
versions.

## Tools

All are pinned in `mise.toml` and installed by `mise install`. The versions
are in the template `mise.toml.example` and are the reference for CI. Python
tools (ruff, pytest, mypy) come from `[dependency-groups].dev` in the root
`pyproject.toml`.

| Tool | Version | Purpose |
|---|---|---|
| [ruff](https://docs.astral.sh/ruff/) | ≥ 0.6 | Python linter and formatter |
| [pytest](https://pytest.org/) | ≥ 8 | Tests |
| [mypy](https://mypy-lang.org/) | ≥ 1.11 | Type checking (strict) |
| [markdownlint-cli2](https://github.com/DavidAnson/markdownlint-cli2) | 0.18.1 | Markdown style |
| [shellcheck](https://www.shellcheck.net/) | 0.11.0 | Errors in shell scripts |
| [shfmt](https://github.com/mvdan/sh) | 3.14.1 | Script formatting |
| [prettier](https://prettier.io/) | 3.9.10 | JSON, JSONC and YAML formatting |
| [commitizen](https://commitizen-tools.github.io/commitizen/) | 4.19.3 | Commit message format (Conventional Commits) |
| node | 24 | Runtime for markdownlint-cli2 and prettier |

Bash itself is used for the syntax check (`bash -n`), without execution.
`mise run exec:check` covers what neither of them can see: a script that is
not executable. shellcheck and `bash -n` read the file, so a missing
execution bit passes both and only fails when someone runs the script — from
a hook, typically, where it is easy to miss.

## Commands

| Task | Effect |
|---|---|
| `mise run check` | Check everything, change nothing — identical to CI |
| `mise run lint` | Check Python, Markdown, shell, syntax |
| `mise run test` | Run tests |
| `mise run typecheck` | Check types |
| `mise run fix` | Fix and format everything possible |
| `mise run lint:py` | Check Python only (ruff check) |
| `mise run lint:py:fix` | Fix Python issues automatically |
| `mise run lint:md` | Check Markdown only |
| `mise run lint:md:fix` | Fix Markdown issues automatically |
| `mise run lint:sh` | Check shell scripts |
| `mise run lint:syntax` | Check bash syntax |
| `mise run format:py` | Format Python (ruff format) |
| `mise run format:py:check` | Check that Python is formatted |
| `mise run format` | Format shell scripts (shfmt) |
| `mise run format:check` | Check that shell is formatted |
| `mise run format:data` | Format JSON, JSONC and YAML (prettier) |
| `mise run format:data:check` | Check that JSON, JSONC and YAML are formatted |
| `mise run template:check` | Check that `mise.toml.example` matches `mise.toml` |
| `mise run nav:check` | Check that every page under `docs/` is in the `nav` of `zensical.toml` |
| `mise run exec:check` | Check that every script under `scripts/` is executable |
| `mise run commit` | Write a commit message interactively (commitizen) |
| `mise run commit:check` | Check commit messages; default range `HEAD~1..HEAD` |
| `mise run hooks:install` | Install the git hooks (also runs on entering the directory) |
| `mise run pre-commit` | What the git pre-commit hook runs — the full `check` |
| `mise run commit-msg` | What the git commit-msg hook runs — the message check |
| `mise run docs:build:check` | Build the docs and check all links |
| `mise run docs:serve` | Docs locally in the browser, with live reload |

`mise run lint` runs its four checks in parallel (`depends`) and fails as soon
as one of them fails. `mise run check` bundles everything CI checks.

## Configuration

- **`pyproject.toml`** — Ruff (line length, rules), pytest (test paths) and
  mypy (`strict = true`) in a single file.
- **`.markdownlint.json`** — the Markdown rules. Also read by the VS Code
  extension `davidanson.vscode-markdownlint`, so editor and CI report the
  same.
- **`.markdownlint-cli2.jsonc`** — glob patterns and exclusions for the CLI.
- **`.markdownlintignore`** — exclusions (`.venv/`, `.docker-ws/`,
  `node_modules/`) for the VS Code extension; `markdownlint-cli2` takes its
  exclusions from the `.jsonc`.
- **`.prettierrc.json`** — formatting for JSON, JSONC and YAML: 2 spaces, LF,
  `trailingComma: all`.
- **`.prettierignore`** — scope of prettier. Markdown is excluded there on
  purpose: it belongs to markdownlint-cli2, and two formatters on the same
  files would disagree. `docs/`, `.cache/` and the local directories are also
  out.
- **`.editorconfig`** — indentation, line endings, final newline; applies to
  all editors regardless of plugins. Explicit sections for `*.{json,jsonc}`
  and `*.{yml,yaml}` mirror the prettier settings.
- **`[tool.commitizen]` in `pyproject.toml`** — Conventional Commits as the
  commit message format. `mise run commit` writes a message interactively,
  `mise run commit:check` validates a range.

### Commit messages

The history follows Conventional Commits (`feat:`, `fix:`, `docs:`, …) and
often did so before this was configured — commitizen makes the rule explicit
instead of relying on habit.

```bash
mise run commit                      # guided message
mise run commit:check                # last commit
./scripts/check-commits.sh origin/main..HEAD   # a range
```

`scripts/check-commits.sh` resolves the range and treats an empty one as
success: on a fresh clone there may be nothing to check, and `cz check`
exits non-zero with "No commit found with range". The script exists because
mise does not expand `${VAR:-default}` in a `run` line — the default reached
git verbatim.

Commitizen can also bump versions and write a changelog. That is **not**
enabled (`update_changelog_on_bump = false`, `version` stays manual): in a
template repo a version bump is not a meaningful event.

### Git hooks

Two hooks enforce the checks at commit time. `.git/hooks/` is not versioned,
so they are installed from `scripts/install-hooks.sh` — idempotently, and
automatically when an activated shell enters the project:

```toml
[hooks]
enter = "mise run hooks:install"
```

| Hook | Runs | Effect |
|---|---|---|
| `pre-commit` | `mise run check` | Nothing broken reaches a commit |
| `commit-msg` | `mise run commit-msg` | The message follows Conventional Commits |

The hooks are a convenience, not the guarantee: `git commit --no-verify`
skips them, and automated changes come from elsewhere anyway. The same checks
run in CI, which cannot be skipped.

`scripts/install-hooks.sh` only writes a hook when it is absent.
`mise generate git-pre-commit --write` moves an existing hook to `<hook>.old`,
so calling it on every `cd` would rotate the hook away and back.

**Requires `mise activate`** in the shell — without activation mise does not
see directory changes and the `enter` hook never fires. In that case run
`mise run hooks:install` once by hand.

### Template and real file

`mise.toml.example` must define the same tools and tasks as `mise.toml` — CI
uses the template, locally the real file runs. If they diverge, CI checks
something different from what the developer runs. `mise run template:check`
(part of `mise run check`) compares both and fails on divergence. Comments are
not compared.

`MD013` (line length) is deliberately disabled: the documentation is formatted
to 80 characters, but tables and links regularly exceed that, and forced
wrapping makes them harder to read.

Code blocks need a language tag (`MD040`). Directory trees and sample output
are marked `text`, commands `bash`.

## shfmt style

`shfmt` runs with `--indent 2 --case-indent`, matching the indentation in the
existing script. The style is mirrored in `.editorconfig` so editors do the
same while typing. `mise run format` changes files; before a commit,
`mise run format:check` only checks.

## Documentation as a website

`zensical.toml` builds `docs/` into a searchable website with
[Zensical](https://zensical.org/), the successor to Material for MkDocs by the
same team. Zensical also reads `mkdocs.yml` unchanged, but the native TOML
format is used here. The Markdown files remain the source — the site generator
does not modify them.

| Task | Effect |
|---|---|
| `mise run docs:serve` | Local server at <http://127.0.0.1:8000>, live reload |
| `mise run docs:build` | Builds to `.site/` (not versioned) |
| `mise run docs:build:check` | Same strict build — part of `check` and CI |

The build runs with `strict: true`: **dead relative links and missing anchors
break it.** It is the only link checker in the project — see below.

Only `invalid_links` and `invalid_link_anchors` are evaluated in the
`[project.validation]` table. MkDocs' keys for omitted files and absolute links
(`omitted_files`, `absolute_links`, `unrecognized_links`) have no equivalent in
Zensical and are ignored without a warning, so they are not used.

`site_dir` must be inside the project root — Zensical rejects an absolute path
outside it and a symlink that resolves outside it. The output therefore always
lands in `.site/`, which is gitignored.

Zensical is pre-1.0 and therefore pinned to an exact version in
`pyproject.toml`. On a strict failure it exits with code 1 but prints a
traceback instead of a clean message; the exit code is what CI reads.

### Links to files outside `docs/`

Zensical only serves `docs_dir`; `../AGENTS.md` breaks the build.
`docs/agents.md` is a pointer page for cases where the file should appear in
the website.

## CI

`.github/workflows/lint.yml` runs on push to `main`, on pull requests and
manually. It installs the tools via `jdx/mise-action` from `mise.toml` — the
file is versioned and contains no secrets.

CI starts **no container**. The image is ~800 MB and startup takes ~60 seconds;
for a check that is disproportionate. Whether Langflow starts is verified
locally ([Operations](langflow/operations.md)).

## What is not checked here

- **Docker behavior** — needs a running daemon; locally via
  `mise run langflow:status`.
- **Links to external websites** — `zensical build --strict` checks relative
  links and anchors within `docs/`, not whether `https://…` targets are
  reachable.
- **Navigation completeness** — Zensical does not warn about files missing
  from `nav`. `mise run nav:check` closes that gap: it fails when a page under
  `docs/` has no entry in `nav`, and when a `nav` entry points at a missing
  file.
- **`mise.toml` and `mise.local.toml`** — TOML configuration, not a target of
  the checks. CI uses `mise.toml.example`; `mise.local.toml` is never read.
- **VS Code settings** — `.vscode/settings.json` makes the editor format on
  save, but it is a per-machine convenience. The `format:data:check` in CI is
  what actually enforces formatting; a missing extension does not weaken it.

## Related pages

- [Development](development.md) — workspace and tools
- [Requirements](requirements.md)
- [Conventions](conventions.md)
- [Operations](langflow/operations.md)
