# diy-cam-timer-for-meiko-dv80

> **Status: untested. This repository is not usable for the moment.**
> The firmware, the web interface and the simulator are written, but they
> have not been tested as a whole. Parts of the behaviour are still open
> decisions. Do not connect the board to the machine. The agreed requirements,
> their status and the open questions are in
> [docs/specification.md](docs/specification.md).

ESP32-based replacement for the electromechanical cam timer (85.5 s cycle, three relays: cleaning agent, wash cycle, rinse aid) of a MEIKO DV 80 commercial hood-type dishwasher.

The firmware is built with [PlatformIO](https://platformio.org/). The repository also contains the Python environment for PlatformIO and scripts, commit message checks, lint and formatting, CI and the documentation.

## Layout

```text
.
├── mise.toml              tools, environment, tasks (versioned)
├── mise.local.toml        secrets and machine values (not versioned)
├── pyproject.toml         Python tooling: Ruff, PlatformIO, commitizen, Zensical
├── uv.lock                exact versions (versioned)
├── platformio.ini         firmware configuration (ESP32, Arduino)
├── src/                   firmware source code
├── scripts/               repository scripts (checks, hooks)
├── docs/                  documentation, entry: docs/index.md
├── AGENTS.md              environment and rules for AI agents
└── CLAUDE.md              points to AGENTS.md
```

## Quick start

```bash
# 1. Create the local configuration (holds the secrets, if any)
cp mise.local.toml.example mise.local.toml

# 2. Install tools and confirm trust
mise trust
mise install

# 3. Set up the Python environment
uv sync

# 4. Check that everything works
mise run check
```

`mise run` without a task lists all available commands.

## Commands

| Task | Effect |
|---|---|
| `mise run lint` | Check Python, Markdown, shell, syntax |
| `mise run format:py` | Format Python (ruff) |
| `mise run fix` | Fix and format everything possible |
| `mise run check` | Check everything, change nothing — same as CI |
| `mise run docs:serve` | Documentation as a website in the browser (live reload) |
| `mise run fw:build` | Compile the firmware for the ESP32 |
| `mise run fw:upload` | Flash the firmware to the connected ESP32 over USB |
| `mise run fw:ota` | Flash the firmware over Wi-Fi (OTA) |
| `mise run fw:uploadfs` | Upload the web page over USB |
| `mise run sim:web` | Run the web interface simulator on the PC |
| `mise run fw:monitor` | Show the serial output of the ESP32 |

Full list: `mise tasks ls`, details under
[Checks and formatting](docs/checks.md).

## Requirements

| Tool | Tested with | Purpose |
|---|---|---|
| [mise](https://mise.jdx.dev/getting-started.html) | 2026.10.15 | All tools and tasks |
| git | 2.53.0 | Versioning |
| bash | 5.3 | Scripts |

Python, uv and PlatformIO are installed through mise and uv and do not need to be preinstalled.

Full guide: **[docs/requirements.md](docs/requirements.md)**

## Security

- **`mise.local.toml` holds secrets** (API keys) and is excluded via `.gitignore`. Never commit it.
- **No secrets in documentation, commits or answers** — not even as examples.

## Documentation

Full documentation: **[docs/index.md](docs/index.md)** — as a website with
`mise run docs:serve` at <http://127.0.0.1:8000>.

- [Mission and status](docs/project.md) — why, where we stand, what is open
- [Development](docs/development.md) — Python environment and tools
- [Checks and formatting](docs/checks.md) — lint, formatting, CI
- [Requirements](docs/requirements.md) — tools and setup
- [Conventions](docs/conventions.md) — how these docs are structured

## License

Not determined.
