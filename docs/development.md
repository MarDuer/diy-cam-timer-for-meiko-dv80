# Development

[← Back to overview](index.md)

How the workspace is structured, how applications live inside it and which
tools are available.

## The uv workspace

There is **exactly one virtual environment** (`.venv` in the project root) and
**exactly one `uv.lock`** — even with several applications inside. That is a
uv *workspace*:

```text
pyproject.toml          root: tools, Ruff, pytest, mypy
uv.lock                 all versions, resolved together
.venv/                  one environment for everything
apps/
├── example/
│   ├── pyproject.toml    name, dependencies of this application
│   ├── src/example/      source code
│   └── tests/            tests
└── another-one/
    └── …
```

The entry `members = ["apps/*"]` in the root `pyproject.toml` picks up every
subdirectory of `apps/`. There is no list to maintain when an application is
added or removed.

**Why a workspace instead of separate environments:** an agent working on two
applications should not have to juggle two `uv sync` runs, two `.venv`
directories and two sets of versions. Shared dependencies are resolved once;
a conflict surfaces immediately instead of later during assembly.

## Adding an application

```bash
cp -r apps/example apps/my-app
```

Then in `apps/my-app/pyproject.toml`:

- set `name` to the new name
- adjust `packages` under `[tool.hatch.build.targets.wheel]`
- rename the `src/example/` directory accordingly and move `tests/` with it

```bash
uv sync --all-packages
mise run test
```

## Removing an application

```bash
rm -rf apps/my-app
uv sync --all-packages     # clean up the lock file and environment
```

Nothing else: there is no entry in a central list.

## Dependencies

```bash
# Inside an application
cd apps/my-app
uv add requests

# Development tool for the whole workspace
uv add --dev pytest-xdist
```

`uv add` writes into the `pyproject.toml` of the respective application and
updates `uv.lock` and `.venv` in the same step.

> **`uv.lock` is versioned.** It pins exact versions including hashes and
> makes the state reproducible — on another machine, in CI and for the agent
> that picks up work a week later.

## Tools and how to reach them

Everything runs through mise tasks so the command is always the same:

| Tool | Task | What it does |
|---|---|---|
| pytest | `mise run test` | Tests under all `apps/*/tests/` |
| pytest | `mise run test:watch` | Re-run tests on every change (looponfail) |
| ruff check | `mise run lint:py` | Style and error checking |
| ruff format | `mise run format:py` | Formatting |
| mypy | `mise run typecheck` | Type checking in strict mode |
| — | `mise run fix` | Fix and format everything possible |
| — | `mise run check` | Check everything, change nothing (same as CI) |

## Tool configuration

All settings live in the root `pyproject.toml`, not scattered across
individual files:

| Section | Content |
|---|---|
| `[tool.uv.workspace]` | Which directories are applications |
| `[dependency-groups].dev` | Development dependencies |
| `[tool.ruff]` | Line length, target version, rule selection |
| `[tool.pytest.ini_options]` | Where tests live |
| `[tool.mypy]` | `strict = true` |

For a concrete project this is the place to adjust or disable a tool — or to
remove it entirely from `mise.toml` and `pyproject.toml`.

## What the template deliberately includes

The repo is built as a template: it contains more than a single small project
needs. When deriving a project, prune what does not fit. What exists and what
it is for:

| Component | Intended for | Remove it when … |
|---|---|---|
| uv workspace | Several applications, shared dependencies | single project — then one `pyproject.toml` is enough |
| mypy strict | Code that lives long | prototype — then remove `mise run typecheck` |
| `apps/example/` | Showing the structure | the first real project exists |
| Langflow | Example of a Docker service | no such service is needed |
| Rust (`rust = "1.99.1"`) | Components with a native toolchain | no Rust code is built — nothing in the repo uses it yet |
| `docs/` conventions | Traceability | rarely — that is the core of the template |
| `.markdownlint*`, shellcheck, shfmt | Docs and scripts | no Markdown or shell in the project |

## Related pages

- [Checks and formatting](checks.md) — commands and CI
- [Requirements](requirements.md) — setting up the tools
- [Conventions](conventions.md) — how the docs are structured
