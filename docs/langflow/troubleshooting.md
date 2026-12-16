# Langflow — troubleshooting

[← Back to overview](../index.md)

Every problem listed here actually occurred during setup and has been
verified.

## Startup aborts: "LANGFLOW_SUPERUSER_PASSWORD is not set"

**Cause:** `AUTO_LOGIN` is `false` (the default) but no password is set.
Langflow would abort anyway with `ValueError: Username and password must be
set`; the script catches it earlier.

**Fix:** Generate a password and enter it in `mise.local.toml`:

```bash
openssl rand -base64 24
```

## Not reachable from the LAN, but locally

**Cause:** The port is bound to `127.0.0.1` only.

**Check:**

```bash
docker inspect langflow --format '{{json .HostConfig.PortBindings}}'
ss -tln | grep 7860
```

If it says `127.0.0.1:7860`, the container listens locally only.

**Fix:** In `mise.local.toml`:

```toml
BIND_ADDR = "0.0.0.0"
LANGFLOW_CORS_ORIGINS = "http://192.168.0.126:7860,http://localhost:7860"
```

Then restart. Note: no firewall is active on this host — the port is then open
to the whole LAN. Login must stay enabled.

## Login fails, but the page loads

**Cause:** Usually the CORS origins. If they are missing, Langflow disables
credentials and session cookies are not set.

**Check:**

```bash
docker logs langflow 2>&1 | grep -i cors
```

If the wildcard warning appears, the origins are unset or wrong.

**Fix:** `LANGFLOW_CORS_ORIGINS` must contain **exactly** the URL shown in the
browser (scheme, IP/hostname and port). `http://192.168.0.126:7860` and
`http://localhost:7860` are different origins.

**Test the login directly:**

```bash
mise exec -- bash -c 'curl -s -o /dev/null -w "%{http_code}\n" \
  -X POST http://127.0.0.1:7860/api/v1/login \
  -H "Content-Type: application/x-www-form-urlencoded" \
  --data-urlencode "username=langflow" \
  --data-urlencode "password=$LANGFLOW_SUPERUSER_PASSWORD"'
```

`200` = password correct, `401`/`403` = wrong password.

## Password changed, but login still uses the old one

**Cause:** Langflow creates the superuser in the database on first start and
does not re-read `LANGFLOW_SUPERUSER_PASSWORD` afterwards. An existing
superuser is not overwritten.

**Fix:** Change the password in the UI, or reinitialize the workspace (see
below). On reinitialization the password in `mise.local.toml` must match the
desired value.

## Switching from auto-login to login (historical)

When switching from `AUTO_LOGIN=true` to `false` on an existing workspace there
are two problems:

1. The existing superuser has a randomly generated password
   (`get_auto_login_superuser_password`). `get_or_create_super_user` returns
   `None` when a superuser exists — the configured password is **not** set.
   Login fails.
2. `teardown_superuser` tries to delete the unused default superuser on
   shutdown (`last_login_at` is empty). That fails because of the flows that
   reference the user via foreign key → `RuntimeError`.

**Fix:** Rebuild the workspace.

```bash
mise run langflow:stop
mv .docker-ws/langflow-ws .docker-ws/langflow-ws.old
mise run langflow
```

The starter projects are recreated automatically. Export your own flows
beforehand!

## Flows gone after container restart

**Cause:** `LANGFLOW_SAVE_DB_IN_CONFIG_DIR` is missing. Langflow then puts the
SQLite DB into the package directory (`/app/.venv/lib/…/langflow.db`), which
is not mounted.

**Check:**

```bash
ls -la .docker-ws/langflow-ws/langflow.db
```

If the file is missing, the mount was wrong.

**Fix:** The script already sets the variable. If the container was started
manually, it is missing — always use `mise run langflow`.

## Files in the workspace owned by root

**Cause:** Container started without `--user`, so the image default (uid 1000)
writes — with a different host UID that creates foreign files.

**Fix:** The script passes `--user $(id -u):0`. For leftovers:

```bash
sudo chown -R "$(id -u):$(id -g)" .docker-ws/langflow-ws
```

## Flow fails: "Access to IP address … is blocked by SSRF protection"

**Symptom:** A component (API Request, Web Search, URL) should reach a service
in the LAN or on the host. The log says
`Access to IP address <ip> is blocked by SSRF protection` or
`Hostname <name> resolves to blocked IP address(es): …`.

**Cause:** Langflow blocks private networks and loopback addresses. The target
is not in `LANGFLOW_SSRF_ALLOWED_HOSTS`.

**Check:**

```bash
docker inspect -f '{{range .Config.Env}}{{println .}}{{end}}' langflow \
  | grep SSRF
```

**Fix:** Add the target in `mise.local.toml` and recreate the container —
important, `stop` **and** `start`; a plain restart is not enough:

```bash
mise run langflow:stop && mise run langflow
```

Details on format and the security trade-off:
[Configuration](configuration.md#reaching-internal-targets-ssrf-allowlist).

## Container is `unhealthy`

```bash
mise run langflow:logs -- --no-follow
```

Often: startup still in progress (wait out the 90 s startup phase), or a
migration error after a version change. In the latter case restore the backup
and start with the previous version.

## Related pages

- [Operations](operations.md) — backup, updates
- [Decisions](decisions.md) — background
