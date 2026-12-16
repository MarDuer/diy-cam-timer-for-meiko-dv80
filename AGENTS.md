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

A working environment for AI-assisted software development — intended as a
**template**. It ships more than any single project needs: an agent should
find everything it needs to start working without setting up tools first.
When deriving a concrete project, delete whatever does not fit.

There are **two kinds of content**, and both are normal parts of the project:

1. The **development baseline** — uv workspace, `apps/`, lint, tests, CI,
   documentation conventions. This is the core.
2. **Services as examples** — currently Langflow as a Docker container. It
   runs, but it is not the purpose of the repo; it shows what a service looks
   like in this environment.

When changing something here, it is usually one of:

| File | Content |
|---|---|
| `mise.toml` | Tools, environment, all tasks |
| `pyproject.toml` | uv workspace, Ruff, pytest, mypy |
| `zensical.toml` | Documentation website |
| `apps/*/` | The applications |
| `scripts/langflow.sh` | The example service |
| `docs/` | Documentation |

## Environment

| | |
|---|---|
| Host | Linux, working directory `/home/markus/workspace/ai-uv-workspace` |
| Shell | bash (`set -euo pipefail` in scripts) |
| mise | 2026.10.15 — tools, tasks and `[env]` |
| Python | 3.12 via uv 0.13.1, one `.venv` for the whole workspace |
| Docker | 29.9.1, socket access without `sudo` |
| Langflow | 1.12.6, container `langflow`, port `7860` (optional) |
| Language | Documentation and comments in English |

`.venv/` and `uv.lock` belong together and are managed by uv. The environment
is **never** created by hand.

## Hard rules

**1. Never read, print or commit secrets.**
`mise.local.toml` is not versioned and contains **real, valid** secrets
(OpenRouter key, Langflow password). No `cat`, no `git add` of that file, no
values in commit messages, logs, diffs or answers. `mise.toml` contains no
secrets and is versionable — only values that apply to everyone belong there.

The secrets are additionally marked with `redact = true`, which makes
`mise run` mask their values in its output. That is a safeguard against
accidental logging, **not** access control: `mise env` still prints the
plaintext. Do not rely on it.
If a value is needed, ask the user. Documentation contains placeholders and
the command that produces the value — never the value itself.

**2. `.docker-ws/` holds user data.**
It contains `langflow.db` and `secret_key` (the JWT secret). Do not version
it, do not delete it, do not "tidy it up". Without `secret_key`, stored
credentials are lost beyond recovery.

**3. `uv.lock` is versioned, `.venv` is not.**
Dependency changes go through `uv add`; that updates `pyproject.toml`,
`uv.lock` and `.venv` in one step. Never edit the lock file by hand.

**4. Commands run through mise.**
`mise.toml` loads `[env]` only into the environment of `mise run …`. Calling
`./scripts/langflow.sh start` directly does not see those values and starts
with the script's defaults — notably `BIND_ADDR=127.0.0.1` and no password,
which aborts.

```bash
mise run test              # tests (pytest)
mise run lint              # Python, Markdown, shell, syntax
mise run typecheck         # mypy, strict
mise run format:py         # format Python
mise run format:data       # format JSON, JSONC, YAML
mise run commit            # interactive commit message (Conventional Commits)
mise run commit:check      # validate commit messages
mise run hooks:install     # install git hooks (also runs on entering)
mise run fix               # fix and format everything possible
mise run check             # check everything, change nothing — same as CI
mise run docs:serve        # documentation website (http://127.0.0.1:8000)
mise run langflow          # start the example service
mise run langflow:stop     # stop and remove it
mise run langflow:logs     # logs (options: -- --no-follow --tail N)
mise run langflow:status   # status and health
mise run langflow:shell    # shell inside the container
```

`mise run` without a task lists everything.

**5. Changed environment variables require a new container.**
All `--env` values are set at `docker run` time. `stop && start` is required;
a plain `docker restart` is not enough.

**6. Update documentation in the same step.**
When behavior, defaults or variables change, update the affected page under
`docs/` immediately. Documentation that contradicts the code is worse than no
documentation. How the docs are structured:
[docs/conventions.md](docs/conventions.md).

**7. No structural decisions without asking.**
Deliberately built this way and not to be "improved": no `docker-compose.yml`,
no `latest` image tag, no auto-login with `BIND_ADDR=0.0.0.0`, no named
volumes instead of a bind mount. The reasoning is in
[docs/langflow/decisions.md](docs/langflow/decisions.md).

**8. Commits and pushes only on request.**
Never commit unprompted, never push unprompted. Commit messages follow
Conventional Commits (`feat:`, `fix:`, `docs:`, …); `mise run commit:check`
validates them.

**9. Language: English.**
All documentation, comments, commit messages, task descriptions and code
identifiers are written in English — even when the conversation with the user
is in German.

**10. `mise trust`**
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
├── pyproject.toml         uv workspace, Ruff, pytest, mypy
├── uv.lock                exact versions (versioned)
├── apps/                  one application per subdirectory
│   └── example/           template: src/, tests/, pyproject.toml
├── scripts/check-template.sh  compares mise.toml with its template
├── scripts/check-nav.sh   checks that every docs page is in zensical nav
├── scripts/check-executable.sh  checks that every script is executable
├── scripts/check-commits.sh  validates commit messages (commitizen)
├── scripts/install-hooks.sh  installs the git hooks (idempotent)
├── scripts/langflow.sh    the only code that touches the container
├── docs/                  full documentation, entry: docs/index.md
│   ├── index.md
│   ├── project.md         mission, status, open items
│   ├── agents.md          pointer to AGENTS.md in the repository root
│   ├── development.md     workspace, applications, tools
│   ├── requirements.md
│   ├── checks.md          lint, tests, formatting, CI
│   ├── conventions.md
│   └── langflow/          overview, getting-started, configuration,
│                          operations, troubleshooting, decisions
├── .github/workflows/     CI (lint.yml)
├── .claude/               settings for Claude Code
│   └── settings.json      shared permissions (versioned)
├── .markdownlint.json     Markdown rules (CLI and VS Code)
├── .markdownlint-cli2.*   globs for markdownlint-cli2
├── .markdownlintignore    exclusions for the VS Code extension
├── .prettierrc.json       JSON/JSONC/YAML formatting (mise run format:data)
├── .prettierignore        scope of prettier — Markdown is excluded
├── .editorconfig          indentation and line endings
├── .vscode/               editor recommendations (versioned)
└── .docker-ws/            Langflow workspace (ignored, user data)
    └── langflow-ws/       langflow.db, secret_key, knowledge_bases/
```

## Configuration

Two files, loaded together by mise:

- **`mise.toml`** — versioned, no secrets. For values that apply to everyone
  who checks out the project.
- **`mise.local.toml`** — ignored, all secrets and machine-specific values.
  Takes precedence over `mise.toml`.

The script reads environment variables only. Relevant variables:

| Variable | Effect |
|---|---|
| `LANGFLOW_SUPERUSER_PASSWORD` | required; without a value `start` refuses (local) |
| `BIND_ADDR` | `0.0.0.0` = LAN, `127.0.0.1` = local only (local) |
| `LANGFLOW_CORS_ORIGINS` | must name the actual LAN IP and port (local) |
| `LANGFLOW_SSRF_ALLOWED_HOSTS` | internal targets flows may reach (local) |
| `LANGFLOW_VERSION` | image tag, pinned, stable tags only |
| `LANGFLOW_PORT` | host port, default `7860` |

"local" means: the active value lives in `mise.local.toml`, not in
`mise.toml`. The latter only holds the defaults for fresh checkouts.
Details and pitfalls: [docs/langflow/configuration.md](docs/langflow/configuration.md).

## Verify, don't assume

```bash
mise run check                            # everything, same as CI
mise run test                             # tests only
curl -fsS http://127.0.0.1:7860/health    # Langflow health directly
mise run langflow:status                  # container + health
docker inspect -f '{{range .Config.Env}}{{println .}}{{end}}' langflow \
  | grep -v PASSWORD                      # set env, without secrets
mise run langflow:logs -- --no-follow     # last log lines
```

The container needs ~30–60 s to become `healthy` after starting.

## Known pitfalls

| Symptom | Cause |
|---|---|
| `permission denied … docker.sock` | user not in the `docker` group |
| `uv: command not found` | mise not trusted or not active (`mise install`) |
| Tests run in the wrong directory | `testpaths`/`members` in `pyproject.toml` do not match |
| Login fails, cookie missing | `LANGFLOW_CORS_ORIGINS` does not match the address used |
| `Access to IP address … blocked by SSRF protection` | target missing from `LANGFLOW_SSRF_ALLOWED_HOSTS` |
| Flows gone after container recreation | `LANGFLOW_SAVE_DB_IN_CONFIG_DIR=true` removed |
| Files in the workspace owned by root | `--user` argument removed |
| Broken links in the docs website | link target outside `docs/`, or anchor missing |
| Numbers in the docs are wrong | values in the docs are current state, not examples |

Full symptom → cause → fix:
[docs/langflow/troubleshooting.md](docs/langflow/troubleshooting.md).

## Definition of done

- [ ] Affected documentation under `docs/` updated
- [ ] `mise run check` passes without errors
- [ ] For Langflow behavior changes: `stop && start` actually executed and
      `status` checked
- [ ] No secrets in diff, commit message or answer
- [ ] No commit, no push without a request
