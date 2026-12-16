# Requirements

[← Back to overview](index.md)

What must be present on the system before this project works. Tested on
Ubuntu 26.04.1 LTS with the versions below; newer versions are unproblematic,
older ones may differ.

## Overview

| Tool | Tested with | Required | Purpose |
|---|---|---|---|
| [mise](#mise) | 2026.10.15 | yes (recommended) | Tasks, tools, `[env]` configuration |
| [git](#git) | 2.53.0 | yes | Versioning |
| [bash](#bash) | 5.3.9 | yes | Runs the scripts under `scripts/` |
| [python/uv](#python-and-uv) | 3.12 / 0.13.1 | yes | Development: environment, tests, linting |
| [rust](#rust) | 1.99.1 | no | Available for components that need it; installed by mise |
| [Docker](#docker) | 29.9.1 | only for Langflow | The container |
| [curl](#curl) | 8.18.0 | only for Langflow | Health check in the script |
| [openssl](#openssl) | 3.5.5 | no | Generating a password |
| [Check tools](checks.md) | — | no | ruff, pytest, mypy, markdownlint, shellcheck, shfmt |

Check what is present:

```bash
for t in mise git docker bash curl openssl rustc; do
  printf '%-8s ' "$t"; command -v "$t" >/dev/null && "$t" --version 2>&1 | head -1 || echo "MISSING"
done
```

## mise

Used for the task definitions and the configuration via `[env]`. Without mise
the script still works, but with the defaults in the script — notably
`BIND_ADDR=127.0.0.1` and without login-capable configuration from
`mise.toml`.

Installation: see <https://mise.jdx.dev/getting-started.html>

> **Trust:** mise loads a `mise.toml` including `[env]` and tasks only once the
> project is marked as trusted. On first use mise asks interactively; ahead of
> time, non-interactively:
>
> ```bash
> mise trust
> ```
>
> Check: `mise trust --show` → `<project path>: trusted`

## Docker

The container is started via `docker run`. **Docker Compose is not needed** —
there is deliberately no compose file.

What is needed:

1. Docker Engine ≥ 24 (tested: 29.9.1)
2. Access to the Docker socket **without `sudo`**

Without socket access every command fails with
`permission denied while trying to connect to the Docker daemon socket`.

**Check:**

```bash
docker ps            # must work without sudo
```

**Set up** (once, then log in again):

```bash
sudo usermod -aG docker "$USER"
```

> **Security note:** membership in the `docker` group is effectively
> equivalent to root — containers can be started with arbitrary host
> directories and permissions. Whoever does not want that access uses rootless
> Docker or prefixes commands with `sudo`.

## git

Only needed to clone or version the repository. Not required to merely run the
container.

For commits an identity must be configured, otherwise git aborts with
"Please tell me who you are":

```bash
git config user.name  "…"
git config user.email "…"
```

`--global` applies to all repos; without the flag only to the current one.

## bash

The scripts use bash features (arrays, `local`, `BASH_SOURCE`) but run with
every common bash version. Do not invoke them with `sh`.

## curl

Used in the script for the health check after startup and by `status`.
Present on practically every Linux system.

## openssl

Only for generating the superuser password:

```bash
openssl rand -base64 24
```

Alternatives: `pwgen`, `head -c 32 /dev/urandom | base64`, or a password
manager.

## Python and uv

Declared as tools in `mise.toml` (`python = "3.12"`, `uv = "latest"`) and
installed automatically by mise. They are the baseline for development: uv
creates `.venv` and resolves `uv.lock`; pytest, ruff and mypy run inside it.

**They are not required for running Langflow** — Langflow runs exclusively in
the container with its own Python environment.

Set up:

```bash
uv sync --all-packages
```

Details: [Development](development.md).

## Rust

Declared as a tool in `mise.toml` (`rust = "1.99.1"`) and installed by
`mise install`. Nothing in the repository is written in Rust yet — it is
present for components that need a native toolchain (for example a Python
extension or a standalone CLI).

Verified: `cargo --version` reports 1.99.1.

Not required for the Python baseline or for Langflow. If a concrete project
does not need it, remove the line from `mise.toml` — see
[Development](development.md#what-the-template-deliberately-includes).

## Network and ports

| Port | Purpose |
|---|---|
| `7860` | Langflow web interface and API |

Relevant only for Langflow. The port must be free on the host:

```bash
ss -tln | grep 7860      # must not output anything
```

If the port is changed, see [Configuration](langflow/configuration.md#change-the-port).

## Optional: firewall

On the tested system no firewall is active (`ufw` and `firewalld` inactive).
With an active firewall, port `7860` must be opened, otherwise Langflow is
unreachable despite a correct `BIND_ADDR`:

```bash
# ufw
sudo ufw allow 7860/tcp

# firewalld
sudo firewall-cmd --add-port=7860/tcp --permanent && sudo firewall-cmd --reload
```

## Related pages

- [Development](development.md) — workspace and tools after the requirements are met
- [Getting started](langflow/getting-started.md) — starting Langflow
- [Configuration](langflow/configuration.md) — adjusting ports and addresses
- [Troubleshooting](langflow/troubleshooting.md) — when something is unreachable
