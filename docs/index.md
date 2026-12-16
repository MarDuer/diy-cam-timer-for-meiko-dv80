# Documentation — ai-uv-workspace

Central overview of all documentation in this project.

## Contents

### Project

- [Mission and status](project.md) — Why this repo exists, where it stands, what is open
- [Development](development.md) — Workspace, applications, tools
- [Requirements](requirements.md) — Required tools, versions, setup
- [Checks and formatting](checks.md) — Lint, tests, formatting, CI
- [Conventions](conventions.md) — Structure, extension and style of these docs
- [AGENTS.md](agents.md) — Environment and rules for AI agents

### Services

- [GitLab](gitlab/overview.md) — Hosting environment for this repository:
  setup, configuration, client access, operations
- [Langflow](langflow/overview.md) — Example of a service in a container:
  architecture, configuration, operations, troubleshooting, decisions

## Quick access

| I want to … | File |
|---|---|
| Know what we are working on | [Mission and status](project.md) |
| Set up the project | [Requirements](requirements.md) |
| Add an application | [Development](development.md#adding-an-application) |
| Check before committing | [Checks and formatting](checks.md) |
| Start Langflow | [Getting started](langflow/getting-started.md#starting) |
| Connect to GitLab | [Client access](gitlab/client-access.md) |
| Back up GitLab | [Operations](gitlab/operations.md#backup) |
| Solve a problem | [Troubleshooting](langflow/troubleshooting.md) |
| Understand why it is built this way | [Decisions](langflow/decisions.md) |

## Layout

```text
docs/
├── index.md          ← this file
├── project.md        ← mission, status, open items
├── agents.md         ← pointer to AGENTS.md in the repository root
├── development.md    ← workspace and tools
├── requirements.md   ← system requirements
├── checks.md         ← lint, tests, formatting, CI
├── conventions.md    ← how the docs are maintained
├── gitlab/           ← hosting environment for this repository
│   ├── overview.md
│   ├── getting-started.md
│   ├── configuration.md
│   ├── client-access.md
│   └── operations.md
└── langflow/         ← one directory per component
    ├── overview.md
    ├── getting-started.md
    ├── configuration.md
    ├── operations.md
    ├── troubleshooting.md
    └── decisions.md
```

New components get their own directory under `docs/` and are linked here
under "Contents". Details: [Conventions](conventions.md).
