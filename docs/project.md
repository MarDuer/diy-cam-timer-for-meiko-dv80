# Project — mission and status

[← Back to overview](index.md)

This page answers what the rest of the documentation takes for granted:
**why** this repo exists, **where** it currently stands and **what** comes
next. A new session should read this page first, then [AGENTS.md](agents.md)
for the rules.

## Mission

A **template repo as a working environment for AI-assisted development of
various applications**. It is cloned per application and equipped so that an
agent can work without preparation: tools, tests, lint, CI, rules and
documentation conventions are all in place.

The benchmark is not "minimal" but **"the agent feels at home"**: it should
not have to set up an environment before it can write code.

## Guiding decision: generous first, then prune

This is the central instruction and explains why the repo ships more than any
single small project needs.

1. **Now:** build in everything useful and try it out. Better one component
   too many than one missing when the next project comes along.
2. **For a concrete project:** delete whatever is not needed. Do not comment
   it out, do not leave a "maybe later" — remove it.

To make pruning easy, each component stands on its own: applications live
under `apps/*` (no central register), tools hang off individual mise tasks.
The pruning list is in
[Development](development.md#what-the-template-deliberately-includes).

**Not** part of the mission: being an application project. There is no
production code; `apps/example/` only shows the structure.

## Status

Last rebuild: 2026-10-25, commit `244fb9a`.

| Area | State |
|---|---|
| Python baseline | uv workspace, `apps/*`, one `.venv`, one `uv.lock` |
| Rust | Declared in `mise.toml`, used by nothing yet — a prune candidate |
| Tools | ruff, pytest (+ xdist), mypy strict, markdownlint, shellcheck, shfmt, prettier |
| mise tasks | 27 tasks; `mise run` without a task lists them |
| Agent files | `AGENTS.md` (authoritative), `CLAUDE.md` (pointer) |
| Claude Code | `.claude/settings.json` (versioned): permissions for secrets, `.docker-ws/`, commits |
| CI | `.github/workflows/lint.yml`, uses `mise.toml.example` |
| Docs | `docs/` following its own conventions, Langflow as an example; `mise run nav:check` enforces complete navigation |
| Langflow | Example service, data in `.docker-ws/` (not versioned) |

Everything above is verified: `mise run check` passes without errors.

## Open

| Item | Why it is open |
|---|---|
| `.vscode/settings.json` | Excluded via `.gitignore` — recommendations currently do not reach the template |
| Remote and template flag | Remote `origin` points at GitLab (`gitlab-lan:markus/ai-uv-workspace.git`), not GitHub. The GitHub template flag therefore does not apply; `gh` is not installed |
| No concrete application project | Only `apps/example/` so far; the first real use case is missing |
| License | Marked "not determined" in `README.md` |

## Deliberately not introduced

### Claude Code skills (`.claude/skills/`)

**Checked:** 2026-10-25. A skill is a packaged workflow that an agent loads
for a recurring task.

**Decision:** Not introduced.

**Reasoning:** The one workflow that justified a skill — creating a docs page
and forgetting to register it in `zensical.toml` — is now covered by
`mise run nav:check`. What remains is a four-step order that
[Conventions](conventions.md) already states in five lines. A skill would be a
second place for the same rules, and this repo is built on one source and a
pointer (`CLAUDE.md` → `AGENTS.md`).

**Cost:** The remaining manual step — linking a new page from `index.md` and
from its neighbouring pages — is not enforced. A skill would not enforce it
either, only remind. If that turns out to bite, the answer is a check, not a
skill.

**Second reason, practical:** `.claude/` is blocked for the agent by the
auto-mode classifier as self-modification. Every skill would have to be
created by hand, which makes a collection of them expensive to maintain and to
keep in sync with `docs/`.

Kept for a later attempt: a skill for **pruning this template for a concrete
project**. That step touches `mise.toml`, `pyproject.toml`, `docs/`,
`scripts/`, `AGENTS.md` and `.github/` at once, happens once per project, and
is covered by no check.

## Rules for new sessions

- Before changes: read [AGENTS.md](agents.md) — it contains the environment,
  hard rules and pitfalls.
- Update this page after larger rebuilds. It describes the current state;
  stale statements here are misleading.
- Never read or print secrets (`mise.local.toml`, `.docker-ws/`).
- No commit and no push without a request.

## Related pages

- [Development](development.md) — workspace and tools
- [Conventions](conventions.md) — how these docs are structured
- [AGENTS.md](agents.md) — working instructions for agents
