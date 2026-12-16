# GitLab — configuration

[← Back to overview](../index.md)

Every setting of the running instance in one place, with the reason it has the
value it has. The source of truth is the Portainer stack; `/etc/gitlab/gitlab.rb`
inside the container is generated from it and must not be edited by hand.

## Stack definition

```yaml
services:
  web:
    image: 'gitlab/gitlab-ce:19.5.1-ce.0'
    restart: always
    hostname: 'lmddocker'
    container_name: gitlab-ce
    environment:
      GITLAB_OMNIBUS_CONFIG: |
        external_url 'http://192.168.0.172:1080'
        gitlab_rails['gitlab_shell_ssh_port'] = 2222
        gitlab_rails['smtp_enable'] = false
        puma['worker_processes'] = 2
        sidekiq['max_concurrency'] = 10
        prometheus_monitoring['enable'] = false
    ports:
      - '1080:1080'
      - '1443:443'
      - '2222:22'
    volumes:
      - '/srv/docker-productive/gitlab/config:/etc/gitlab'
      - '/srv/docker-productive/gitlab/logs:/var/log/gitlab'
      - '/srv/docker-productive/gitlab/data:/var/opt/gitlab'
    shm_size: '256m'
    networks:
      - gitlab

  gitlab-runner:
    image: 'gitlab/gitlab-runner:alpine'
    container_name: gitlab-runner
    restart: always
    depends_on:
      - web
    volumes:
      - '/var/run/docker.sock:/var/run/docker.sock'
      - '/srv/docker-productive/gitlab/gitlab-runner:/etc/gitlab-runner'
    networks:
      - gitlab

networks:
  gitlab:
    name: gitlab-network
```

Volume paths must be **absolute**: a Portainer stack resolves relative paths
against its own working directory, not against a directory you choose.

## Settings

### Image tag

`19.5.1-ce.0`, pinned. A moving `latest` tag upgrades the instance on every
container restart, including database migrations, at a moment nobody chose.
With a pinned tag an upgrade is a deliberate edit of this stack.

Upgrading later: change the tag, deploy, wait for the migrations. Never skip
more than one major version.

### `external_url`

```ruby
external_url 'http://192.168.0.172:1080'
```

Two things depend on it, and both cause a specific failure when wrong:

1. **Every URL GitLab generates** — clone URLs, links in mails, absolute
   redirects. It must name the address actually used in the browser, including
   the port.
2. **The port nginx listens on inside the container.** With `:1080` in the
   URL, nginx listens on 1080. Publishing `1080:80` then maps to a closed port:
   the container reports healthy, the web UI is unreachable.

So the published port must match the port in `external_url` — here `1080:1080`.

### `gitlab_shell_ssh_port`

```ruby
gitlab_rails['gitlab_shell_ssh_port'] = 2222
```

The container's SSH daemon listens on 22, but the host publishes it as 2222.
Without this line the UI offers `git@host:group/project.git`, which tries port
22 — the host's own sshd, not GitLab. The line only changes the URLs GitLab
displays; the port mapping is what makes the connection possible.

### Ports

| Published | Container | Purpose |
|---|---|---|
| `1080:1080` | 1080 | web UI and git over HTTP |
| `1443:443` | 443 | reserved for TLS, unused today |
| `2222:22` | 22 | git over SSH |

A changed mapping only takes effect when the container is **recreated**, not
restarted. In Portainer that means redeploying the stack.

### Resource limits

| Setting | Value | Reason |
|---|---|---|
| `puma['worker_processes']` | 2 | enough for a handful of users |
| `sidekiq['max_concurrency']` | 10 | fewer threads, less memory |
| `prometheus_monitoring['enable']` | `false` | saves ~500 MB RAM |
| `shm_size` | 256 MB | PostgreSQL needs shared memory |

### Mail

```ruby
gitlab_rails['smtp_enable'] = false
```

No MTA on the host. With SMTP enabled GitLab retries delivery and fills the
logs with failures. Password resets then only work through
`gitlab-rake gitlab:password:reset`.

## Where the configuration lives

| Path | Content | Versioned |
|---|---|---|
| Portainer stack | the definition above | in Portainer |
| `/srv/docker-productive/gitlab/config/` | generated `gitlab.rb`, secrets, SSH host keys | no — part of the data |
| `/srv/docker-productive/gitlab/logs/` | all service logs | no |
| `/srv/docker-productive/gitlab/data/` | repositories, database, uploads, backups | no |

The SSH **host** keys live in `config/ssh/`. Replacing the container keeps
them; deleting `config/` generates new ones and every client sees a changed
host key on the next connection.

## Related pages

- [Getting started](getting-started.md) — creating the stack
- [Client access](client-access.md) — the client side of these settings
- [Operations](operations.md) — backup and updates
