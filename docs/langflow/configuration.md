# Langflow — configuration

[← Back to overview](../index.md)

Configuration happens through the `[env]` block in two files that mise loads
together: `mise.toml` (versioned, no secrets) and `mise.local.toml` (not
versioned, secrets and machine-specific values). The script reads environment
variables only and applies sensible defaults for anything missing there.

## Variables

### Set in mise.toml

| Variable | Current value | Purpose |
|---|---|---|
| `LANGFLOW_SUPERUSER` | `langflow` | Username of the admin account |
| `BIND_ADDR` | `127.0.0.1` | Default; the active value is local |
| `LANGFLOW_CORS_ORIGINS` | localhost | Default; the LAN address is local |
| `LANGFLOW_SSRF_ALLOWED_HOSTS` | localhost, 127.0.0.1 | Default; your own LAN is local |

These values apply to everyone who checks out the project. They are
deliberately restrictive: no LAN exposure, no internal targets.

### Set in mise.local.toml

| Variable | Purpose | Sensitive |
|---|---|---|
| `LANGFLOW_SUPERUSER_PASSWORD` | Password; without a value `start` refuses | yes |
| `OPENROUTER_API_KEY` | Key for OpenRouter | yes |
| `ANTHROPIC_AUTH_TOKEN` | The same key, for Claude Code | yes |
| `BIND_ADDR` | e.g. `0.0.0.0` for LAN access | no |
| `LANGFLOW_CORS_ORIGINS` | your own LAN address | no |
| `LANGFLOW_SSRF_ALLOWED_HOSTS` | your own LAN and services | no |

The machine-specific values override the defaults from `mise.toml` because
`mise.local.toml` takes precedence.

### Optional (default in the script)

| Variable | Default | Purpose |
|---|---|---|
| `LANGFLOW_VERSION` | `1.12.6` | Image tag |
| `CONTAINER_NAME` | `langflow` | Container name |
| `LANGFLOW_PORT` | `7860` | Host port |
| `WS_DIR` | `.docker-ws/langflow-ws` | Workspace on the host |
| `LANGFLOW_AUTO_LOGIN` | `false` | `true` = no login (local only!) |

## Typical changes

### Change the port

```toml
LANGFLOW_PORT = "8088"
```

The CORS origins must name the new port — otherwise the login fails:

```toml
LANGFLOW_CORS_ORIGINS = "http://192.168.0.126:8088,http://localhost:8088"
```

Then `mise run langflow:stop && mise run langflow`.

### Local access only

```toml
BIND_ADDR = "127.0.0.1"
```

The LAN origins are then unnecessary and can be removed.

### Update the version

```toml
LANGFLOW_VERSION = "<new version>"
```

Without this line the default in the script applies (`1.12.6`). Use only tags
that exist on Docker Hub and are **stable** — dev and RC tags (`*.dev*`,
`*rc*`) do not belong here. After a switch, observe the
[migration notes](operations.md#updates).

### Disable login (local tests only)

```toml
LANGFLOW_AUTO_LOGIN = "true"
BIND_ADDR = "127.0.0.1"
```

> Only permitted when the port is bound to `127.0.0.1`. With auto-login and
> `0.0.0.0`, every device in the LAN has full access without authentication.

## Why explicit CORS origins?

Langflow prints a warning at startup:

> CORS: wildcard origin ('*') is configured together with
> `CORS_ALLOW_CREDENTIALS=true`; disabling credentials …

Wildcard plus credentials is invalid per the CORS specification. Langflow then
disables credentials — and login cookies no longer work. With explicit origins
that does not happen. Verified: after setting them the warning no longer
appears and login returns a valid session.

## Reaching internal targets (SSRF allowlist)

Langflow protects against SSRF: components that fetch URLs — **API Request**,
**Web Search**, **URL**, **SQL Executor**, **A2A Agent** — must not reach
private networks, loopback addresses or cloud metadata endpoints
(`169.254.169.254`). The protection is enabled by default in 1.12.6
(`ssrf_protection_enabled = True`), the allowlist is empty.

An internal search engine (e.g. SearXNG) or a Firecrawl server in the LAN is
therefore rejected with `Access to IP address … is blocked by SSRF
protection`. The address must go into the allowlist:

```toml
LANGFLOW_SSRF_ALLOWED_HOSTS = "localhost,127.0.0.1,192.168.0.0/24,firecrawl,*.internal.company.local"
```

Format: comma-separated, spaces optional, no protocol and no port — only
hostnames, IPs, CIDR ranges or `*.domain`:

| Entry | Effect |
|---|---|
| `firecrawl` | exact hostname |
| `192.168.0.42` | exact IP |
| `192.168.0.0/24` | the whole LAN |
| `*.internal.company.local` | all subdomains, including the domain itself |

After a change, recreate the container —
`mise run langflow:stop && mise run langflow`. A plain container restart is not
enough because the variable is set at `docker run` time.

**To try it out:** `<http://localhost:7860>` reaches Langflow itself. A flow
with *API Request* to that address shows whether the allowlist takes effect.

> **Security note:** every allowlist is an opening. `192.168.0.0/24` allows
> flows to reach **every** device in the LAN, including router admin pages and
> NAS devices. If only one service is needed, enter its hostname or IP, not the
> whole network. `169.254.169.254` never belongs in the list.

## Secrets

Split across two files that mise loads together:

| File | Content | Versioned |
|---|---|---|
| `mise.toml` | values that apply to everyone (ports, model, bind address) | yes |
| `mise.local.toml` | secrets and machine-specific values | no |

`mise.local.toml` takes precedence over `mise.toml`. It contains
`LANGFLOW_SUPERUSER_PASSWORD`, `OPENROUTER_API_KEY` and
`ANTHROPIC_AUTH_TOKEN`; the template is `mise.local.toml.example`.

Verified: both files are listed by `mise config ls`, and
`mise run langflow:status` sees the secrets from `mise.local.toml`.
`mise.toml` no longer contains any secrets.

## Masking secrets (redact)

Secrets are written as a table and marked with `redact = true`:

```toml
[env]
LANGFLOW_SUPERUSER_PASSWORD = { value = "…", redact = true }
```

This makes mise replace the value in the output of `mise run` with
`[redacted]` — even if a task prints it by accident:

```text
[task] $ echo "password=$LANGFLOW_SUPERUSER_PASSWORD"
password=[redacted]
```

Verified in mise 2026.10.15, also from `mise.local.toml`. `mise env
--redacted --json` lists the marked variables.

**What redact does not do:** it encrypts nothing and prevents no read access.
`mise env` prints the real values, and anyone who can read the file sees the
secrets in plaintext. Redact protects against accidental logging, not against
access. The rule "never print secrets" in
[`AGENTS.md`](../agents.md) remains necessary.

Alternatives with more protection, both requiring extra effort:

| Approach | What it provides | Cost |
|---|---|---|
| `mise.local.toml` + `redact` | secrets outside git, not in logs | plaintext on disk |
| age encryption (`{ age = "…" }`) | ciphertext in the repo, key separate | `experimental = true`, key management |
| `[secrets]` (fnox) | secrets from 1Password/AWS, per task only | extra tools, `mise env` does not receive them |

For a single-workstation environment the first row is sufficient.

## Related pages

- [Operations](operations.md) — backup and updates
- [Decisions](decisions.md) — reasoning behind the defaults
