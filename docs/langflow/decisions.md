# Langflow — decisions

[← Back to overview](../index.md)

Every decision with context, reasoning and the costs it brings. The purpose:
in six months, understand why something is the way it is — not just what.

## Fixed version instead of `latest`

**Decision:** `langflowai/langflow:1.12.6`, pinned.

**Context:** At setup time the `latest` tag pointed at `1.14.0.dev0` — a
nightly dev build, not a stable version. The newest stable line was `1.12.x`.

**Reasoning:** A dev build as the default would be an uncontrollable risk for
productive flows. Changes should happen deliberately.

**Cost:** Updates are manual. In return, every version change is a decision and
not an accident.

## Bind mount instead of named volume

**Decision:** `.docker-ws/langflow-ws` → `/app/langflow`

**Reasoning:** The data is visible inside the project. Backup is a `tar`,
inspecting the SQLite DB needs no `docker cp`, and the data survives
`docker rm`.

**Cost:** No volume management, no automatic cleanup. Acceptable for a single,
clearly localized service.

## Database in the config dir

**Decision:** `LANGFLOW_SAVE_DB_IN_CONFIG_DIR=true`

**Context:** In Langflow 1.12.6 `save_db_in_config_dir` defaults to `false`.
The DB then lands in the package directory
(`Path(langflow.__file__).parent`), i.e. under `/app/.venv/…`.

**Reasoning:** Without this flag the bind mount would have no effect on the
actual user data. Flows would be lost when the container is removed — and
`stop` removes the container deliberately.

**Verified:** After setting it, `langflow.db` actually resides in
`.docker-ws/langflow-ws/`.

## Login instead of auto-login

**Decision:** `LANGFLOW_AUTO_LOGIN=false` as the default in the script.

**Reasoning:** The container is reachable from the LAN and no firewall runs on
the host. Without login, every device in `192.168.0.0/24` would have full
access to flows and the credentials stored in them.

**Cost:** The password has to be managed. The script refuses to start without
one so the insecure state does not arise by accident.

## `0.0.0.0` as BIND_ADDR in mise.toml

**Decision:** The script default is `127.0.0.1`; `mise.toml` explicitly sets
the value for LAN access, `mise.local.toml` holds the active setting.

**Reasoning:** The safe variant is the default. Opening up to the LAN requires
a deliberate, visible line.

## Explicit CORS origins

**Decision:** `LANGFLOW_CORS_ORIGINS` is set.

**Reasoning:** Langflow's wildcard defaults are incompatible with
`CORS_ALLOW_CREDENTIALS=true`. Langflow then disables credentials, so login
cookies stop working. It manifests as "login does not work" without the cause
being obvious.

## Container user = host UID

**Decision:** `--user $(id -u):0`

**Reasoning:** Files in the workspace are owned by the calling user on the
host, not by `1000`. The image is prepared for `1000:0` with `g+rwX`, so GID 0
works regardless of the host UID.

## Restart policy `no`

**Decision:** The container does not start automatically after a reboot.

**Reasoning:** Chosen deliberately. A service that starts unbidden after boot
and opens a port in the LAN is not wanted.

**Cost:** Manual `mise run langflow` after every reboot.

## mise as the only interface

**Decision:** Tasks in `mise.toml`, configuration in the `[env]` block.

**Reasoning:** One place for configuration and operation. The script stays free
of secrets and still works without mise using defaults.

## SSRF protection stays on, allowlist instead of disabling it

**Decision:** `LANGFLOW_SSRF_PROTECTION_ENABLED` stays at the default
(`true`); internal targets are opened up via `LANGFLOW_SSRF_ALLOWED_HOSTS`.

**Context:** For an internal search engine and Firecrawl, flows need access to
private addresses. Langflow blocks those by default.

**Reasoning:** Flows contain user-supplied URLs and can be steered by prompt
injection. A globally disabled SSRF protection then also opens
`169.254.169.254` (cloud metadata) and every device in the LAN. The allowlist
limits the opening to what is actually needed.

**Cost:** Every new internal service needs an entry and a container rebuild.
The list grows over time and has to be maintained — an entry for
`192.168.0.0/24` is convenient but opens the whole LAN.

## What was rejected

- **`docker-compose.yml`** — for a single container more ceremony than value.
  `docker run` with named arguments is easier to read here.
- **Docker network** — not needed as long as only one container runs. Once e.g.
  a Postgres or Ollama instance is added, a compose file or a user-defined
  network is the right next step.
- **Avoiding a workspace reset** — checked and rejected when switching to
  login: the existing superuser would have kept its random password and
  `teardown_superuser` would have failed on the flow foreign keys.
  Reinitialization was the only clean path; the old workspace remains as
  `langflow-ws.old`.

## Related pages

- [Overview](overview.md) — architecture
- [Troubleshooting](troubleshooting.md) — symptoms related to these decisions
