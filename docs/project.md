# Project — mission and status

[← Back to overview](index.md)

This page answers what the rest of the documentation takes for granted:
**why** this repo exists, **where** it currently stands and **what** comes
next. A new session should read this page first, then [AGENTS.md](agents.md)
for the rules.

## Mission

An **ESP32 replacement for the electromechanical cam timer** of a MEIKO DV 80
hood-type commercial dishwasher. The original timer runs an 85-second cycle
with 4 channels; the firmware reproduces that program on an ESP32. The
firmware is built with **PlatformIO**.

The repository also carries the tooling around the firmware: a Python
environment (PlatformIO, scripts, commit messages, documentation), lint and
formatting checks, CI, and the documentation website.

## Status

Last update: 2026-12-16 (firmware skeleton added).

| Area | State |
|---|---|
| Python environment | one `.venv` and `uv.lock`; PlatformIO 6.2.0, commitizen, Ruff, Zensical |
| Firmware | PlatformIO project in the root: board `esp32dev`, Arduino. Access point and home Wi-Fi (configured on the web page), OTA updates, configuration web page with password, configurable cycle length (default 85.5 s), channel configuration stored in flash, GPIO outputs for eight channels, start, pause and reset buttons |
| Web simulator | `tools/simulator/server.py` (`mise run sim:web`) serves the same page and API on the PC |
| Tools | ruff, markdownlint, shellcheck, shfmt, prettier, commitizen |
| mise tasks | `mise run` without a task lists them |
| Agent files | `AGENTS.md` (authoritative), `CLAUDE.md` (pointer) |
| Claude Code | `.claude/settings.json` (versioned): permissions for secrets, commits |
| CI | `.github/workflows/lint.yml`, uses `mise.toml.example`; GitLab smoke job in `.gitlab-ci.yml` |
| Docs | `docs/`, published on GitHub Pages by `.github/workflows/pages.yml`; `mise run nav:check` enforces complete navigation |

Removed in the last rebuild: Langflow (Docker service and its documentation),
the example Python application and the Rust toolchain. Pytest and mypy were
removed as well, because no Python code exists yet that they would check.

## Open

| Item | Why it is open |
|---|---|
| Hardware pins | The GPIO pins for the 4 channels and the switching hardware (relay or optocoupler) are not defined |
| Simple passwords | The setup access point and OTA use the password `password` (`src/main.cpp`), which is deliberately simple and must be changed before the board is used anywhere it can be reached by others |
| Access point test | Confirmed by the project owner from a phone |
| Access point | Always on (`CamTimer`, password `password`), next to the home Wi-Fi. The access point uses the router's channel when both are connected. Switchable from the web page: not decided |
| Output test with LEDs | The GPIO outputs were tested over the API; the LEDs on the breadboard are not tested yet |
| Pause and reset buttons | Wired on GPIO 33 and 4 by the owner; the physical test is still open |
| Cycle length after a restart | Stored on the board; the restart test is still open |
| Handle-open input | Not decided: which GPIO and which level |
| Web password change | Planned: change the password via the web interface |
| Test setup for the timer logic | Not decided: a PlatformIO `native` environment would run the timer logic on the PC without the board |
| CI for the firmware | The GitHub checks do not build the firmware yet |
| Template vs. project | The docs still describe the repository as a generic template; to be rewritten for this project |
| Secrets | `mise.local.toml` still holds the former Langflow values; the OpenRouter key is the only one in use |
| `.docker-ws/` | Former Langflow workspace; ignored, not present in this checkout. Keep ignored until its state is known |
| License | Marked "not determined" in `README.md` |

## Deliberately not introduced

### Claude Code skills (`.claude/skills/`)

**Checked:** 2026-10-25. A skill is a packaged workflow that an agent loads
for a recurring task.

**Decision:** Not introduced.

**Reasoning:** The one workflow that justified a skill — creating a docs page
and forgetting to register it in `zensical.toml` — is now covered by
`mise run nav:check`. What remains is a four-step order that
[Conventions](conventions.md) already states in five lines. A skill would be a
second place for the same rules, and this repo is built on one source and a
pointer (`CLAUDE.md` → `AGENTS.md`).

**Cost:** The remaining manual step — linking a new page from `index.md` and
from its neighbouring pages — is not enforced. A skill would not enforce it
either, only remind. If that turns out to bite, the answer is a check, not a
skill.

**Second reason, practical:** `.claude/` is blocked for the agent by the
auto-mode classifier as self-modification. Every skill would have to be
created by hand, which makes a collection of them expensive to maintain and to
keep in sync with `docs/`.

## Rules for new sessions

- Before changes: read [AGENTS.md](agents.md) — it contains the environment,
  hard rules and pitfalls.
- Update this page after larger changes. It describes the current state;
  stale statements here are misleading.
- Never read or print secrets (`mise.local.toml`).
- No commit and no push without a request.

## Related pages

- [Development](development.md) — Python environment and tools
- [Hardware](hardware.md) — boards, pins, output design
- [Conventions](conventions.md) — how these docs are structured
- [AGENTS.md](agents.md) — working instructions for agents
