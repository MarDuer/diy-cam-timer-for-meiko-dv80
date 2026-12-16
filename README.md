# diy-cam-timer-for-meiko-dv80

ESP32-based replacement for the electromechanical cam timer (85s cycle, 4 channels) of a MEIKO DV 80 commercial hood-type dishwasher.

## ai-uv-workspace

Working environment for AI-assisted software development. It contains
everything an agent and a human need to work: tools via
[mise](https://mise.jdx.dev/), a Python baseline via
[uv](https://docs.astral.sh/uv/), linting, tests, CI and rules in a single
file that AI tools read automatically.

The repo is designed as a **template**: clone it for a concrete project and
delete whatever is not needed. There is no central list to maintain — the
applications are discovered through a directory pattern.

## Layout

```text
.
├── mise.toml              tools, environment, all tasks (versioned)
├── mise.local.toml        secrets and machine values (not versioned)
├── pyproject.toml         uv workspace, Ruff, pytest, mypy
├── uv.lock                exact versions (versioned)
├── apps/                  one application per subdirectory
│   └── example/           template that shows layout and tests
├── scripts/               management scripts
├── docs/                  documentation, entry: docs/index.md
├── AGENTS.md              environment and rules for AI agents
└── CLAUDE.md              points to AGENTS.md
```

## Quick start

```bash
# 1. Create the local configuration (holds the secrets)
cp mise.local.toml.example mise.local.toml

# 2. Install tools and confirm trust
mise trust
mise install

# 3. Set up the Python environment
uv sync --all-packages

# 4. Check that everything works
mise run check
```

`mise run` without a task lists all available commands.

## Commands

| Task | Effect |
|---|---|
| `mise run test` | Tests (pytest) |
| `mise run lint` | Check Python, Markdown, shell, syntax |
| `mise run typecheck` | Check types (mypy, strict) |
| `mise run format:py` | Format Python (ruff) |
| `mise run fix` | Fix and format everything possible |
| `mise run check` | Check everything, change nothing — same as CI |
| `mise run docs:serve` | Documentation as a website in the browser (live reload) |
| `mise run langflow` | Start the Langflow container (optional service) |

Full list: `mise tasks ls`, details under
[Checks and formatting](docs/checks.md).

## Adding an application

```bash
cp -r apps/example apps/my-app
# Adjust the name in apps/my-app/pyproject.toml
uv sync --all-packages
```

The uv workspace discovers it automatically via `members = ["apps/*"]` in the
root `pyproject.toml`. Details: [Development](docs/development.md).

## Requirements

| Tool | Tested with | Purpose |
|---|---|---|
| [mise](https://mise.jdx.dev/getting-started.html) | 2026.10.15 | All tools and tasks |
| [Docker](https://docs.docker.com/engine/install/) | 29.9.1 | Langflow only |
| git | 2.53.0 | Versioning |
| bash, curl | 5.3 / 8.18 | Scripts |

Python, uv and Rust are installed by mise and do not need to be preinstalled.

Full guide: **[docs/requirements.md](docs/requirements.md)**

## Security

- **`mise.local.toml` holds the secrets** (API keys, login password) and is
  excluded via `.gitignore`. Never commit it.
- **`.docker-ws/` is excluded.** It contains the database and `secret_key`.
- **No secrets in documentation, commits or answers** — not even as examples.

## Documentation

Full documentation: **[docs/index.md](docs/index.md)** — as a website with
`mise run docs:serve` at <http://127.0.0.1:8000>.

- [Mission and status](docs/project.md) — why, where we stand, what is open
- [Development](docs/development.md) — workspace, applications, tools
- [Checks and formatting](docs/checks.md) — lint, tests, CI
- [Requirements](docs/requirements.md) — tools and setup
- [Conventions](docs/conventions.md) — how these docs are structured
- [Langflow](docs/langflow/overview.md) — example of a service

## License

Not determined.
