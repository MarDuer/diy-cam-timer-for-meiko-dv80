# Requirements

[← Back to overview](index.md)

What must be present on the system before this project works. Tested on
Ubuntu 26.04.1 LTS with the versions below; newer versions are unproblematic,
older ones may differ.

## Overview

| Tool | Tested with | Required | Purpose |
|---|---|---|---|
| [mise](#mise) | 2026.10.15 | yes | Tools, tasks, `[env]` configuration |
| [git](#git) | 2.53.0 | yes | Versioning |
| [bash](#bash) | 5.3.9 | yes | Runs the scripts under `scripts/` |
| [python/uv](#python-and-uv) | 3.12 / 0.13.1 | yes | Python environment, PlatformIO, commitizen, scripts |
| [Serial access](#serial-access-esp32) | — | yes, to flash the ESP32 | USB access to the DevKit without `sudo` |
| [Check tools](checks.md) | — | no | ruff, markdownlint, shellcheck, shfmt, prettier |

Check what is present:

```bash
for t in mise git bash; do
  printf '%-8s ' "$t"; command -v "$t" >/dev/null && "$t" --version 2>&1 | head -1 || echo "MISSING"
done
```

## mise

Used for the tools, the task definitions and the configuration via `[env]`.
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

## git

Only needed to clone or version the repository.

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

## Python and uv

Declared as tools in `mise.toml` (`python = "3.12"`, `uv = "latest"`) and
installed automatically by mise. uv creates `.venv` and resolves `uv.lock`;
PlatformIO, commitizen, Ruff and the documentation site run inside it.

Set up:

```bash
uv sync
```

Details: [Development](development.md).

## Serial access (ESP32)

The ESP32 DevKit is flashed over USB. The Linux user needs access to the serial
port (`/dev/ttyUSB*` or `/dev/ttyACM*`):

```bash
sudo usermod -aG dialout "$USER"    # once, then log in again
```

Check: `id -nG | grep -w dialout` must print `dialout`. Without this, uploads
fail with a permission error on the port.
