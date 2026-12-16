# GitLab — operations

[← Back to overview](../index.md)

Everyday tasks on the running instance: backup, update, logs, the runner.
Commands run on the GitLab host (`192.168.0.172`).

## Backup

The backup contains the database, the repositories, uploads and the
configuration. It does **not** contain the SSH host keys or
`gitlab-secrets.json`; both live in `config/` and belong in a separate copy.

```bash
docker exec gitlab-ce gitlab-backup create
```

The archive lands in `/var/opt/gitlab/backups`, which is the bind mount
`/srv/docker-productive/gitlab/data/backups` on the host:

```bash
ls -lh /srv/docker-productive/gitlab/data/backups/
```

Copy it off the machine. A backup on the same disk as the data is not a
backup.

Restoring requires the **same version** that created the archive:

```bash
docker exec gitlab-ce gitlab-backup restore BACKUP=<timestamp>
```

The file name carries the timestamp, e.g.
`1750000000_2026_10_24_19.5.1_gitlab_backup.tar` → `<timestamp>` is
`1750000000_2026_10_24_19.5.1`.

Backups of the configuration:

```bash
sudo tar -czf /srv/backups/gitlab-config-$(date +%F).tar.gz \
  -C /srv/docker-productive/gitlab config
```

## Update

The image tag is pinned. An upgrade is an edit of the stack, not an automatic
event:

1. Take a backup (above).
2. Change `image:` in the Portainer stack to the new tag.
3. Deploy. The container runs the database migrations on start.
4. Watch until the web UI returns `200`.

```bash
curl -s -o /dev/null -w '%{http_code}\n' http://192.168.0.172:1080/users/sign_in
```

Rules that avoid most upgrade pain:

- Never skip a **major** version. Read the upgrade path in the GitLab release
  notes.
- Downgrading is not supported. The backup is the way back.
- Migrations can take minutes on a large instance. Do not restart the
  container while they run.

## Logs

Each service writes its own log inside the container:

```bash
docker exec gitlab-ce ls /var/log/gitlab/
```

The ones that matter in practice:

| File | Content |
|---|---|
| `gitlab-rails/production_json.log` | web requests |
| `gitlab-rails/api_json.log` | internal API, including git access checks |
| `gitlab-shell/gitlab-shell.log` | SSH connections and the response from Rails |
| `nginx/gitlab_access.log` | HTTP requests |
| `sidekiq/current` | background jobs |

Tail one directly:

```bash
docker exec gitlab-ce tail -50 /var/log/gitlab/gitlab-shell/gitlab-shell.log
```

`docker logs gitlab-ce` shows an aggregate of all of them and is mostly too
noisy to be useful.

## Service status

```bash
docker exec gitlab-ce gitlab-ctl status
```

A service in `down` state explains most symptoms better than any log line.

## The runner

`gitlab-runner` is part of the stack. Its registration is stored in
`/etc/gitlab-runner/config.toml` on the bind mount, and it is bound to the
instance that issued the token. A reinstalled GitLab therefore leaves the
runner with an invalid token; it starts and fails in a loop.

Register it again — token from *Admin Area → CI/CD → Runners*:

```bash
docker exec -it gitlab-runner gitlab-runner register \
  --non-interactive \
  --url http://192.168.0.172:1080 \
  --token <runner-token> \
  --executor docker \
  --docker-image alpine:latest
```

The runner mounts the host's Docker socket. That gives every job full control
over the host's Docker daemon — acceptable on a private machine, not on shared
infrastructure. If CI is not used, remove the runner service from the stack
instead of leaving it failing.

## Disk space

The data directory grows with repositories, uploads, CI artifacts and
backups. Check it before it becomes a problem:

```bash
df -h /srv
docker system df
```

Old backups are the usual culprit: `backup_keep_time` defaults to 7 days in
the stack (`604800` seconds).

## Related pages

- [Configuration](configuration.md) — all settings
- [Getting started](getting-started.md) — first setup
- [Client access](client-access.md) — connecting from a workstation
