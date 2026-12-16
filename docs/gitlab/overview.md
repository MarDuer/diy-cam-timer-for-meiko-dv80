# GitLab — overview and architecture

[← Back to overview](../index.md)

> **Role in the workspace:** GitLab is the **hosting environment for this
> repository**. It runs on its own machine on the LAN, not on the
> development host. This directory documents how the environment is set up,
> how clients connect to it and how it is operated. Further pages will be
> added as the environment grows.

## What runs where

The development host and the GitLab host are two different machines. That
separation matters for every command in this documentation: containers run on
`192.168.0.172`, working copies and SSH keys live on the development host.

| Property | Value |
|---|---|
| Host | `192.168.0.172` (LAN) |
| Deployment | Docker, managed as a stack in Portainer |
| Image | `gitlab/gitlab-ce:19.5.1-ce.0` (pinned) |
| Container | `gitlab-ce` |
| Web UI | <http://192.168.0.172:1080> |
| Git over HTTP | same address, `/<group>/<project>.git` |
| Git over SSH | `git@192.168.0.172` on port `2222` |
| Data | bind mounts under `/srv/docker-productive/gitlab/` |
| Runner | `gitlab-runner` in the same stack (see [Operations](operations.md)) |

```text
Development host (192.168.0.126)          GitLab host (192.168.0.172)
┌───────────────────────────────┐         ┌──────────────────────────────┐
│ working copy                  │         │ Portainer stack "gitlab"     │
│ ~/.ssh/id_ed25519_gitlab_new  │────────▶│  container: gitlab-ce        │
│                               │  :1080  │   nginx     → web UI, HTTP   │
│ git (HTTP + token)            │────────▶│   gitlab-shell on :22        │
│ git (SSH)                     │  :2222  │   sidekiq, gitaly, postgres  │
└───────────────────────────────┘         │                              │
                                          │ /srv/docker-productive/      │
                                          │   gitlab/{config,logs,data}  │
                                          └──────────────────────────────┘
```

## Why the ports look the way they do

The host's port 22 belongs to the host's own SSH daemon, so the container's
SSH port is published as `2222`. GitLab must know this, otherwise the clone
URLs it displays point at a port where nothing answers.

Likewise, the port in `external_url` is the port nginx listens on **inside**
the container. Publishing `1080:80` while `external_url` names `:1080` leaves
the mapping pointing at a closed port — the container is healthy and the web
UI is unreachable.

Both settings are covered in [Configuration](configuration.md).

## What the environment provides

- **Repositories** under the `markus` namespace, one per project
- **Two access paths**: SSH with a key, HTTP with a personal access token
- **A fresh installation**: no data was carried over from a previous instance

## Pages in this directory

| Page | Content |
|---|---|
| [Getting started](getting-started.md) | Set up the server and make the first login |
| [Configuration](configuration.md) | All settings, with the reasoning behind them |
| [Client access](client-access.md) | Connect with SSH or HTTP, token, config |
| [Operations](operations.md) | Backup, updates, logs, runner |

## Related pages

- [Requirements](../requirements.md) — tools on the development host
- [Development](../development.md) — the workspace that is pushed here
- [Conventions](../conventions.md) — how these pages are maintained
