# Documentation — diy-cam-timer-for-meiko-dv80

Central overview of all documentation in this project.

## Contents

### Project

- [Mission and status](project.md) — Why this repo exists, where it stands, what is open
- [Development](development.md) — Python environment, PlatformIO, tools
- [Hardware](hardware.md) — Boards, GPIO pins, output design
- [MEIKO DV 80](meiko-dv80.md) — The dishwasher, sources and open questions
- [Requirements](requirements.md) — Required tools, versions, setup
- [Checks and formatting](checks.md) — Lint, formatting, documentation build, CI
- [Conventions](conventions.md) — Structure, extension and style of these docs
- [AGENTS.md](agents.md) — Environment and rules for AI agents

### Services

- [GitLab](gitlab/overview.md) — Hosting environment for this repository:
  setup, configuration, client access, operations

## Quick access

| I want to … | File |
|---|---|
| Know what we are working on | [Mission and status](project.md) |
| Set up the project | [Requirements](requirements.md) |
| Run Python scripts or PlatformIO | [Development](development.md) |
| Check before committing | [Checks and formatting](checks.md) |
| Connect to GitLab | [Client access](gitlab/client-access.md) |
| Back up GitLab | [Operations](gitlab/operations.md#backup) |

## Layout

```text
docs/
├── index.md          ← this file
├── project.md        ← mission, status, open items
├── agents.md         ← pointer to AGENTS.md in the repository root
├── development.md    ← Python environment and tools
├── hardware.md       ← boards, GPIO pins, output design
├── meiko-dv80.md     ← the dishwasher, sources, open questions
├── requirements.md   ← system requirements
├── checks.md         ← lint, formatting, documentation build, CI
├── conventions.md    ← how the docs are maintained
└── gitlab/           ← hosting environment for this repository
    ├── overview.md
    ├── getting-started.md
    ├── configuration.md
    ├── client-access.md
    └── operations.md
```

New components get their own directory under `docs/` and are linked here
under "Contents". Details: [Conventions](conventions.md).
