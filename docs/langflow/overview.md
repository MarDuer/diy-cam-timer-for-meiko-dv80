# Langflow — overview and architecture

[← Back to overview](../index.md)

> **Role in the workspace:** Langflow is an **example of a service**, not the
> purpose of this repo. It shows what a Docker service looks like in this
> environment: its own script, configuration via `[env]`, a bind mount, a
> health check and its own documentation under `docs/langflow/`. A concrete
> project that does not need such a service deletes `scripts/langflow.sh`,
> `docs/langflow/`, the `langflow:*` tasks and `.docker-ws/`.

## What runs here

Langflow 1.12.6 in a Docker container on the host `192.168.0.126`.
The application is reachable through the web interface on port `7860` and uses
an SQLite database in the local project directory.

| Property | Value |
|---|---|
| Image | `langflowai/langflow:1.12.6` (pinned) |
| Container name | `langflow` |
| Port | `0.0.0.0:7860 → 7860/tcp` |
| Authentication | Login enabled (`LANGFLOW_AUTO_LOGIN=false`) |
| Superuser | `langflow` |
| Restart policy | `no` — start manually after a reboot |
| Data storage | Bind mount `.docker-ws/langflow-ws` |

## Directory structure

```text
ai-uv-workspace/
├── mise.toml                     configuration, task definitions (versioned)
├── mise.local.toml               secrets (not versioned)
├── scripts/
│   └── langflow.sh               management script
├── docs/                         this documentation
└── .docker-ws/
    ├── langflow-ws/              ← active Langflow workspace
    │   ├── langflow.db           SQLite database (flows, users, config)
    │   ├── secret_key            JWT secret, created automatically
    │   ├── alembic/
    │   ├── profile_pictures/
    │   └── knowledge_bases/
    └── langflow-ws.old/          old workspace (auto-login era, can be removed)
```

The content of `langflow-ws/` grows with use. Initially present are
`langflow.db`, `secret_key`, `alembic/` and `profile_pictures/`;
`knowledge_bases/` appears when the first knowledge base is created.

## Components

### The script

`scripts/langflow.sh` is the only place that touches the container.
There is no `docker-compose.yml` — deliberately, because a single container
with clearly named `docker run` arguments is easier to follow than a compose
file with a single service definition.

The script is idempotent: `start` on a running container changes nothing and
says so, `stop` on a missing container likewise.

### mise as the central interface

All commands run through mise tasks, not directly through the script:

```bash
mise run langflow          # start
mise run langflow:stop
mise run langflow:logs
mise run langflow:status
mise run langflow:shell
```

The reason: mise loads `[env]` from `mise.toml` into the environment. The
script reads configuration exclusively from environment variables; the file
itself contains no secrets. That leaves exactly one place for configuration.

### Persistence

The container writes everything to `/app/langflow`, which is bound to
`.docker-ws/langflow-ws`. It contains:

- **`langflow.db`** — flows, users, project folders, credentials
- **`secret_key`** — signs JWTs; without it existing sessions become invalid
- **`profile_pictures/`** — user profile pictures
- **`knowledge_bases/`** — knowledge bases (created only on first use)

The bind mount (instead of a named volume) is intentional: the data is visible
inside the project directory and can be backed up, inspected or copied
directly.

> **Important:** Without `LANGFLOW_SAVE_DB_IN_CONFIG_DIR=true` Langflow puts
> the database into the package directory (`/app/.venv/…`) and thus outside
> the mount. Details under [Decisions](decisions.md#database-in-the-config-dir).

### User permissions

The container runs with `--user $(id -u):0`, i.e. the host UID and GID 0.
The image is prepared for that (`/app/langflow` is owned by `1000:0` with
`g+rwX`). Effect: files in the workspace are owned by you on the host, not by
root.

## Network

The port is bound to `0.0.0.0`, so it is reachable across the entire LAN.
Since neither `ufw` nor `firewalld` is active on the host, there is no second
layer of protection — authentication is the only access control.

That is why login must stay enabled. `start` refuses to start when
`LANGFLOW_SUPERUSER_PASSWORD` is not set.

## Related pages

- [Getting started](getting-started.md) — starting and first login
- [Configuration](configuration.md) — all variables in detail
- [Decisions](decisions.md) — reasoning behind the architecture
