# AGENTS.md — Working instructions for AI agents

Applies to every agent working in this repository (Claude Code, Codex, Cursor,
Copilot, …). This file describes the environment and the rules. The full
documentation lives under [docs/index.md](docs/index.md) — it is
authoritative; this file is the entry point.

## Read first: mission and status

What this repo is for, where it currently stands, and what is still open is
documented in **[docs/project.md](docs/project.md)**. Read that page first,
before starting any changes — it saves you from having to infer intent from
the current state.

## What this repository is

An ESP32 replacement for the electromechanical cam timer of a MEIKO DV 80
hood-type dishwasher. The firmware is built with **PlatformIO**; the
surrounding tooling (Python, commit messages, documentation) lives in the same
repository.

Content in the repository:

1. **Python tooling** — one `.venv` and `uv.lock` for PlatformIO, scripts,
   commitizen and the documentation site.
2. **Scripts** under `scripts/` — shell, checked by shellcheck and `bash -n`.
3. **Documentation** under `docs/` — Markdown, rendered as a website.

When changing something here, it is usually one of:

| File | Content |
|---|---|
| `mise.toml` | Tools, environment, all tasks |
| `pyproject.toml` | Python tooling: Ruff, PlatformIO, commitizen, Zensical |
| `platformio.ini` | Firmware: board, framework, serial settings |
| `src/` | Firmware source code (C++, Arduino framework) |
| `zensical.toml` | Documentation website |
| `scripts/` | Repository scripts (checks, hooks) |
| `docs/` | Documentation |

## Environment

| | |
|---|---|
| Host | Linux, working directory `/home/markus/Development/diy-cam-timer-for-meiko-dv80` |
| Shell | bash (`set -euo pipefail` in scripts) |
| mise | 2026.10.15 — tools, tasks and `[env]` |
| Python | 3.12 via uv 0.13.1, one `.venv` for the whole repository |
| PlatformIO | 6.2.0, installed in `.venv` (`uv run pio`) |
| Language | Documentation and comments in English |

`.venv/` and `uv.lock` belong together and are managed by uv. The environment
is **never** created by hand.

## Hard rules

**1. Never read, print or commit secrets.**
`mise.local.toml` is not versioned and contains **real, valid** secrets
(OpenRouter key). No `cat`, no `git add` of that file, no values in commit
messages, logs, diffs or answers. `mise.toml` contains no secrets and is
versionable — only values that apply to everyone belong there.

The secrets are additionally marked with `redact = true`, which makes
`mise run` mask their values in its output. That is a safeguard against
accidental logging, **not** access control: `mise env` still prints the
plaintext. Do not rely on it.
If a value is needed, ask the user. Documentation contains placeholders and
the command that produces the value — never the value itself.

**2. `.docker-ws/` holds user data, if it exists.**
It is a leftover of the former Langflow setup. If it is present, it may contain
`langflow.db` and `secret_key`. Do not version it, do not delete it, do not
"tidy it up" without asking.

**3. `uv.lock` is versioned, `.venv` is not.**
Dependency changes go through `uv add` / `uv remove`; that updates
`pyproject.toml`, `uv.lock` and `.venv` in one step. Never edit the lock file
by hand.

**4. Commands run through mise.**
`mise.toml` loads `[env]` only into the environment of `mise run …`. Running a
tool directly bypasses that configuration.

```bash
mise run lint              # Python, Markdown, shell, syntax
mise run format:py         # format Python
mise run format:data       # format JSON, JSONC, YAML
mise run commit            # interactive commit message (Conventional Commits)
mise run commit:check      # validate commit messages
mise run hooks:install     # install git hooks (also runs on entering)
mise run fix               # fix and format everything possible
mise run check             # check everything, change nothing — same as CI
mise run docs:serve        # documentation website (http://127.0.0.1:8000)
mise run fw:build          # compile the firmware (PlatformIO)
mise run fw:upload         # compile and flash the connected ESP32 over USB
mise run fw:ota            # compile and flash the ESP32 over Wi-Fi (OTA)
mise run fw:uploadfs      # upload the web page (data/) over USB
mise run fw:uploadfs:ota  # upload the web page over Wi-Fi
mise run sim:web          # web interface simulator on the PC (127.0.0.1:8080)
mise run fw:build:waveshare   # compile for the Waveshare ESP32-S3 board
mise run fw:upload:waveshare  # flash the Waveshare board over USB
mise run fw:ota:waveshare     # flash the Waveshare board over Wi-Fi
mise run fw:monitor      # serial output of the ESP32
mise run fw:clean        # remove firmware build output (.pio/)
```

`mise run` without a task lists everything.

**5. Update documentation in the same step.**
When behavior, defaults or variables change, update the affected page under
`docs/` immediately. Documentation that contradicts the code is worse than no
documentation. How the docs are structured:
[docs/conventions.md](docs/conventions.md).

**6. No structural decisions without asking.**
Choices such as the board, the framework, the folder layout of the firmware
or the removal of a tool are the user's to make. Propose, then wait.

**7. Commits and pushes only on request.**
Never commit unprompted, never push unprompted. Commit messages follow
Conventional Commits (`feat:`, `fix:`, `docs:`, …); `mise run commit:check`
validates them.

**8. Language: English.**
All documentation, comments, commit messages, task descriptions and code
identifiers are written in English — even when the conversation with the user
is in German.

**9. `mise trust`**
Fresh working copies may not be trusted; then mise loads neither `[env]` nor
tasks. Check with `mise trust --show`, set with `mise trust`. That is a
deliberate confirmation — ask the user if in doubt.

## File map

```text
.
├── AGENTS.md              this file
├── CLAUDE.md              points to AGENTS.md
├── README.md              entry point for humans
├── zensical.toml          documentation website (Zensical)
├── mise.toml              tools, environment, tasks (versioned)
├── mise.local.toml        secrets, loaded by mise (ignored)
├── mise.toml.example      template for mise.toml
├── mise.local.toml.example template for mise.local.toml
├── pyproject.toml         Python tooling: Ruff, PlatformIO, commitizen, Zensical
├── uv.lock                exact versions (versioned)
├── platformio.ini         firmware configuration (board esp32dev, Arduino)
├── src/                   firmware: board, buttons, cycle, network, outputs, settings, web
├── data/index.html        configuration web page (stored on the board)
├── tools/simulator/       Python simulator of the web interface
├── scripts/
│   ├── check-template.sh  compares mise.toml with its template
│   ├── check-nav.sh       checks that every docs page is in zensical nav
│   ├── check-executable.sh  checks that every script is executable
│   ├── check-commits.sh   validates commit messages (commitizen)
│   └── install-hooks.sh   installs the git hooks (idempotent)
├── docs/                  full documentation, entry: docs/index.md
├── .github/workflows/     CI (lint.yml)
├── .claude/               settings for Claude Code
│   └── settings.json      shared permissions (versioned)
├── .markdownlint.json     Markdown rules (CLI and VS Code)
├── .markdownlint-cli2.*   globs for markdownlint-cli2
├── .markdownlintignore    exclusions for the VS Code extension
├── .prettierrc.json       JSON/JSONC/YAML formatting (mise run format:data)
├── .prettierignore        scope of prettier — Markdown is excluded
├── .editorconfig          indentation and line endings
└── .vscode/               editor recommendations (versioned)
```

## Configuration

Two files, loaded together by mise:

- **`mise.toml`** — versioned, no secrets. For values that apply to everyone
  who checks out the project.
- **`mise.local.toml`** — ignored, all secrets and machine-specific values.
  Takes precedence over `mise.toml`.

## Verify, don't assume

```bash
mise run check                 # everything, same as CI
mise run lint:py               # Python only
mise run fw:build        # firmware compiles (not part of mise run check yet)
```

## Known pitfalls

| Symptom | Cause |
|---|---|
| `uv: command not found` | mise not trusted or not active (`mise install`) |
| `uv sync --frozen` fails in CI | `pyproject.toml` changed without `uv lock` |
| Broken links in the docs website | link target outside `docs/`, or anchor missing |
| Numbers in the docs are wrong | values in the docs are current state, not examples |
| Hooks do not run on `cd` | `mise activate` missing in the shell |

## Definition of done

- [ ] Affected documentation under `docs/` updated
- [ ] `mise run check` passes without errors
- [ ] No secrets in diff, commit message or answer
- [ ] No commit, no push without a request
