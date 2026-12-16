# GitLab — client access

[← Back to overview](../index.md)

Two independent ways to reach the repositories: SSH with a key, HTTP with a
personal access token. SSH is more convenient for daily work; HTTP is what CI
systems and scripts use, because it needs no key management.

Everything on this page runs on the **development host**, not on the server.

## SSH

### Create a key

One key per server, named so it can be told apart:

```bash
ssh-keygen -t ed25519 -C "markus@$(hostname)" -f ~/.ssh/id_ed25519_gitlab -N ''
```

`-N ''` means no passphrase. Use a passphrase for a key that leaves your
machine; it is then asked once per session with an agent.

Never share or copy the file without `.pub`. Only the public part goes to the
server:

```bash
cat ~/.ssh/id_ed25519_gitlab.pub
```

### Add it to GitLab

As the user that will push, not as `root`: *Preferences → SSH Keys → Add new
key*. Paste the contents, give it a title that names the machine.

Check the fingerprint shown in the list matches:

```bash
ssh-keygen -lf ~/.ssh/id_ed25519_gitlab.pub
```

A key is bound to one account. A key added to `root` does not grant access to
`markus`'s projects.

### Configure the host

`~/.ssh/config`:

```text
Host gitlab
    HostName 192.168.0.172
    Port 2222
    User git
    IdentityFile ~/.ssh/id_ed25519_gitlab
    IdentitiesOnly yes
```

`IdentitiesOnly yes` stops ssh from offering every key in the agent — the
server allows only a few attempts and rejects the connection when the right
key comes too late.

Permissions matter:

```bash
chmod 600 ~/.ssh/config
```

OpenSSH ignores a config file that others can write, silently.

### Verify SSH access

```bash
ssh -T gitlab
```

Expected:

```text
Welcome to GitLab, @markus!
```

Anything else, including `Permission denied (publickey)`, means the key is not
on the right account. `Connection refused` means the port mapping is missing.

Then check a real repository, not just the greeting:

```bash
git ls-remote gitlab:markus/<project>.git
```

This must list refs. A greeting alone does not prove that repository access
works — it only proves authentication.

### Cloning over SSH

```bash
git clone gitlab:markus/<project>.git
```

The first connection asks whether to trust the host key. Compare the
fingerprint on screen with the one on the server before answering `yes`:

```bash
docker exec gitlab-ce ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub
```

## HTTP with a token

### Create a token

*Preferences → Access Tokens*:

| Field | Value |
|---|---|
| Name | what it is for, e.g. `laptop-cli` |
| Expiration | as short as practical |
| Scopes | `read_repository`, `write_repository`; `api` only when needed |

The value is shown **once**. Treat it like a password: not in the repository,
not in `mise.local.toml`, not in a chat, not in a shell history.

### Using it safely

Git over HTTP authenticates with the token as the **password** and any
username, conventionally `oauth2`. Never put it in the URL — a URL ends up in
`.git/config`, in process lists and in logs.

Instead, let git ask a helper script. `~/.local/bin/git-askpass`:

```bash
#!/usr/bin/env bash
case "$1" in
  [Uu]sername*) printf '%s\n' "oauth2" ;;
  [Pp]assword*) printf '%s\n' "${GIT_ASKPASS_TOKEN:-}" ;;
  *) exit 1 ;;
esac
```

```bash
chmod 700 ~/.local/bin/git-askpass
```

Then per session:

```bash
export GIT_ASKPASS="$HOME/.local/bin/git-askpass"
export GIT_ASKPASS_TOKEN='glpat-…'
```

The token stays in the environment. It does not appear in the command line,
so it does not appear in the process list.

`http.extraHeader` is not a substitute: it works for clone and fetch but is not
reliable for push, where git negotiates its own authentication.

Suppress the history entry when exporting:

```bash
 export GIT_ASKPASS_TOKEN='glpat-…'
```

The leading space keeps the line out of `~/.bash_history` when `HISTCONTROL`
contains `ignorespace` (the default on most distributions).

### Verify HTTP access

```bash
git ls-remote https://192.168.0.172:1080/markus/<project>.git
```

### Cloning over HTTP

```bash
git clone https://192.168.0.172:1080/markus/<project>.git
```

## Which one to use

| | SSH | HTTP |
|---|---|---|
| Setup | key pair, once per machine | token, once per tool |
| Daily use | no prompts | token in the environment |
| Revocation | remove the key | revoke the token |
| CI systems | needs a deploy key | needs a variable |
| Firewall | port 2222 | port 1080 |

For interactive work SSH is less friction. For anything scripted, HTTP with a
short-lived token is easier to rotate.

## Related pages

- [Configuration](configuration.md) — the server side of ports and URLs
- [Operations](operations.md) — backups and the runner
- [Troubleshooting](../langflow/troubleshooting.md#login-fails-but-the-page-loads) — unrelated, but the same shape of problem
