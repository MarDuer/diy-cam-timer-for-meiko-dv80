# Langflow — operations

[← Back to overview](../index.md)

## Commands

| Task | Direct | Effect |
|---|---|---|
| `mise run langflow` | `./scripts/langflow.sh start` | Starts the container |
| `mise run langflow:stop` | `./scripts/langflow.sh stop` | Stops **and removes** it |
| `mise run langflow:logs` | `./scripts/langflow.sh logs` | Follows the logs |
| `mise run langflow:status` | `./scripts/langflow.sh status` | Status, image, port, health |
| `mise run langflow:shell` | `./scripts/langflow.sh shell` | Shell inside the container |

### Log options

```bash
mise run langflow:logs -- --no-follow        # snapshot instead of following
mise run langflow:logs -- --tail 500         # last 500 lines, still following
mise run langflow:logs -- --no-follow --tail 500   # both can be combined
```

The two options do not exclude each other and work in any order. Default:
follow, last 200 lines.

`Ctrl+C` ends only the display, not the container.

### Start behavior

`start` is idempotent:

- container already running → message, no restart
- container exists, not running → removed and recreated
- no password set and `AUTO_LOGIN=false` → abort with an error message

## Health check

The container has a Docker health check on `/health` (interval 10 s, startup
phase 90 s). `status` additionally queries it directly.

States in `docker ps`: `starting` → `healthy` / `unhealthy`.

## Logs

Everything goes to `docker logs` — there is no log file on the host.

```bash
docker logs langflow 2>&1 | grep -i error
```

Langflow additionally writes Alembic migration logs to
`.docker-ws/langflow-ws/alembic/alembic.log`.

## Backup

The complete state lives in `.docker-ws/langflow-ws`. For a consistent backup
the container should be stopped — SQLite uses WAL mode, so `-wal`/`-shm` files
may be part of it while running.

```bash
mise run langflow:stop
tar -czf langflow-backup-$(date +%F).tar.gz -C .docker-ws langflow-ws
mise run langflow
```

Restore: stop the container, unpack the directory, start.

> **Back up `secret_key` as well.** Without it stored credentials can no longer
> be decrypted and existing sessions become invalid.

## Updates

1. Check the target version and set it in `mise.toml` as `LANGFLOW_VERSION`
2. Create a backup (see above)
3. `mise run langflow:stop && mise run langflow`
4. Check the logs for migration errors
5. `mise run langflow:status`

Important points:

- **Use stable tags only** (`1.12.6`, not `latest`). At setup time `latest`
  was a dev build (`1.14.0.dev0`).
- **No automatic downgrade.** An older image on a newer database fails during
  the Alembic migrations. Restore the backup before rolling back.
- The database is migrated automatically on startup.

## Restarting the host

The restart policy is `no` — the container does **not** start automatically
after a reboot. Chosen deliberately. After boot:

```bash
mise run langflow
```

## Related pages

- [Troubleshooting](troubleshooting.md)
- [Configuration](configuration.md)
