# Langflow — getting started

[← Back to overview](../index.md)

## Prerequisites

Docker (socket access without `sudo`), mise, git, bash and curl must be
installed. Details, versions and check commands:
**[Requirements](../requirements.md)**.

Quick check:

```bash
for t in mise git docker bash curl; do
  printf '%-8s ' "$t"; command -v "$t" >/dev/null && echo OK || echo MISSING
done
```

## Setup

If there is no `mise.toml` yet (fresh clone):

```bash
cp mise.toml.example mise.toml
cp mise.local.toml.example mise.local.toml
```

Then generate the superuser password and enter it in **`mise.local.toml`**
under `LANGFLOW_SUPERUSER_PASSWORD`:

```bash
openssl rand -base64 24
```

Also check or adjust the following in `mise.toml` (secret values such as
`OPENROUTER_API_KEY` belong in `mise.local.toml`):

- `BIND_ADDR` — `0.0.0.0` for LAN access, `127.0.0.1` for local only
- `LANGFLOW_CORS_ORIGINS` — must name the actual LAN IP and the port

On the first `mise` invocation in the project mise asks about trust; see
[Requirements](../requirements.md#mise).

## Starting

```bash
mise run langflow
```

On the first start the image is pulled (~800 MB). After that startup takes
about 30–60 seconds until the health check is green.

Check:

```bash
mise run langflow:status
```

Expected output:

```text
NAMES      STATUS                    PORTS
langflow   Up 2 minutes (healthy)    0.0.0.0:7860->7860/tcp, 8080/tcp
Image:     langflowai/langflow:1.12.6
Workspace: /home/markus/workspace/ai-uv-workspace/.docker-ws/langflow-ws -> /app/langflow
UI:        http://localhost:7860
Health:    OK
```

## First login

- **From the LAN:** <http://192.168.0.126:7860>
- **Locally:** <http://localhost:7860>

Sign in with:

- Username: `langflow`
- Password: the value of `LANGFLOW_SUPERUSER_PASSWORD` in
  `mise.local.toml`

A fresh workspace contains 26 starter projects (Basic Prompting, Document Q&A,
Vector Store RAG, …).

## Stopping

```bash
mise run langflow:stop
```

The container is stopped **and removed**. The workspace is left untouched.
On the next `start` a new container is created on the same data.

## Typical workflow

```bash
mise run langflow          # start
mise run langflow:status   # check
mise run langflow:logs     # follow logs (Ctrl+C ends only the display)
mise run langflow:shell    # shell inside the container
mise run langflow:stop     # stop
```

## Related pages

- [Requirements](../requirements.md) — tools and setup
- [Configuration](configuration.md) — changing ports, origins, version
- [Operations](operations.md) — backup, updates, logs
- [Troubleshooting](troubleshooting.md) — when startup fails
