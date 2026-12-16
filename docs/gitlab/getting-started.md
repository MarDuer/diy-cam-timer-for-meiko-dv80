# GitLab — getting started

[← Back to overview](../index.md)

Setting up the server from scratch: create the stack, wait for the first boot,
log in, create the user. Everything here happens on the GitLab host
(`192.168.0.172`).

## Prerequisites

| Requirement | Check |
|---|---|
| Docker with a running daemon | `docker info` |
| A container management UI (Portainer) | reachable in the browser |
| At least 4 GB RAM for the container | `free -h` |
| ~10 GB free disk for image and data | `df -h /srv` |

GitLab needs roughly 4 GB. On a host with less, `puma` and `sidekiq` get
killed by the OOM killer and the web UI shows errors that look unrelated.

## 1. Create the data directories

Three directories, one per mount point. They must exist and be empty for a
fresh installation:

```bash
sudo mkdir -p /srv/docker-productive/gitlab/{config,logs,data}
```

Ownership is set automatically on first start by the image's entrypoint. Only
if the start fails with `Permission denied` on `/var/opt/gitlab`, correct it
manually — `998` is the `git` user inside the image:

```bash
sudo chown -R 998:998 /srv/docker-productive/gitlab/{config,logs,data}
```

## 2. Create the stack

In Portainer: **Stacks → Add stack**, name `gitlab`, and paste the definition
from [Configuration](configuration.md#stack-definition). Deploy it.

Both containers in that stack cannot share a port with an existing
installation — if an old instance still exists, stop it first. Stopping keeps
its volumes; deleting removes them.

## 3. Wait for the first boot

The first start takes 3–5 minutes: the image installs PostgreSQL, runs the
database migrations and configures nginx. Watch it approach:

```bash
curl -s -o /dev/null -w '%{http_code}\n' http://192.168.0.172:1080/users/sign_in
```

`000` while starting, `200` when ready.

If it stays at `000`, check whether nginx answers on the port it was told to
use, from inside the container:

```bash
docker exec gitlab-ce curl -s -o /dev/null -w '%{http_code}\n' \
  http://localhost:1080/users/sign_in
```

`200` here but `000` from outside means the published port and the port in
`external_url` disagree. See [Configuration](configuration.md#ports).

## 4. First login

The root password is generated on first boot and written into the container:

```bash
docker exec gitlab-ce cat /etc/gitlab/initial_root_password
```

Log in as `root` at <http://192.168.0.172:1080>.

**Change the password immediately** under *Edit profile → Password*. The file
is deleted automatically 24 hours after the first boot; after that the account
can only be reached through a reset:

```bash
docker exec -it gitlab-ce gitlab-rake "gitlab:password:reset[root]"
```

## 5. Create the user

*Admin Area → Users → New user*:

| Field | Value |
|---|---|
| Name | your display name |
| Username | the same name the project paths use, e.g. `markus` |
| Access level | `Regular` or `Administrator` |
| Password | set it here, otherwise the user cannot sign in |

The **username becomes the namespace** of all projects: a project named
`docs` created by `markus` lives at `markus/docs`, and its clone URLs contain
that path. Choose it once and keep it.

Skip the onboarding dialog the user sees on first login. It offers to create
a group and a project — neither is needed; projects are created deliberately
by the first push or through the UI.

## 6. Verify

```bash
docker exec gitlab-ce gitlab-rails runner \
  "u = User.find_by(username: 'markus'); p({id: u&.id, admin: u&.admin, state: u&.state})"
```

Expected: an id, `admin: true` or `false`, `state: "active"`.

## Next steps

- [Client access](client-access.md) — SSH key and token, then the first push
- [Configuration](configuration.md) — settings that differ from the default
- [Operations](operations.md) — backup before the instance holds real data

## Related pages

- [Overview](overview.md) — architecture and ports
- [Requirements](../requirements.md) — tools on the development host
