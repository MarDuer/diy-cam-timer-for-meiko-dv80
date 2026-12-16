#!/usr/bin/env bash
###
# Starts Langflow as a Docker container and manages it.
#
#   ./scripts/langflow.sh start     start the container
#   ./scripts/langflow.sh stop      stop and remove the container
#   ./scripts/langflow.sh logs      show logs (follows by default)
#   ./scripts/langflow.sh status    show status and health
#   ./scripts/langflow.sh shell     shell inside the running container
#
# Configuration via environment variables (see below) or directly here.
# The Langflow workspace lives in .docker-ws/langflow-ws.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

# --- Configuration -----------------------------------------------------------
LANGFLOW_VERSION="${LANGFLOW_VERSION:-1.12.6}"
CONTAINER_NAME="${CONTAINER_NAME:-langflow}"
LANGFLOW_PORT="${LANGFLOW_PORT:-7860}"
# Default: local only. Set BIND_ADDR=0.0.0.0 for LAN access.
BIND_ADDR="${BIND_ADDR:-127.0.0.1}"
WS_DIR="${WS_DIR:-$PROJECT_DIR/.docker-ws/langflow-ws}"

# Login is enabled by default. Set to true only for local development!
LANGFLOW_AUTO_LOGIN="${LANGFLOW_AUTO_LOGIN:-false}"
LANGFLOW_SUPERUSER="${LANGFLOW_SUPERUSER:-langflow}"
# The password comes from the environment (e.g. mise.toml). Never stored in the script.
LANGFLOW_SUPERUSER_PASSWORD="${LANGFLOW_SUPERUSER_PASSWORD:-}"
# Without explicit origins Langflow disables credentials (wildcard + cookies).
LANGFLOW_CORS_ORIGINS="${LANGFLOW_CORS_ORIGINS:-}"
# This list lets components (API Request, Web Search, URL) bypass SSRF
# protection for internal targets such as a search engine or Firecrawl.
# Format: comma-separated, exact hostnames, IPs, CIDR ranges, "*.domain".
LANGFLOW_SSRF_ALLOWED_HOSTS="${LANGFLOW_SSRF_ALLOWED_HOSTS:-}"

IMAGE="langflowai/langflow:${LANGFLOW_VERSION}"
URL="http://localhost:${LANGFLOW_PORT}"
HEALTH_URL="http://127.0.0.1:${LANGFLOW_PORT}/health"

# --- Helper functions --------------------------------------------------------
die() {
  printf 'Error: %s\n' "$*" >&2
  exit 1
}

container_exists() {
  docker container inspect "$CONTAINER_NAME" >/dev/null 2>&1
}

container_running() {
  [ "$(docker inspect -f '{{.State.Running}}' "$CONTAINER_NAME" 2>/dev/null)" = "true" ]
}

usage() {
  sed -n '3,13p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'
}

# --- Commands ----------------------------------------------------------------
cmd_start() {
  command -v docker >/dev/null 2>&1 || die "docker is not installed."

  if container_running; then
    printf 'Langflow is already running: %s\n' "$URL"
    return 0
  fi
  if container_exists; then
    docker rm "$CONTAINER_NAME" >/dev/null
  fi

  mkdir -p "$WS_DIR"
  [ -w "$WS_DIR" ] || die "$WS_DIR is not writable."

  # The container runs as uid 1000 / gid 0. We take over the host UID so that
  # files in the bind mount belong to the calling user.
  local run_args=(
    --detach
    --name "$CONTAINER_NAME"
    --restart no
    --user "$(id -u):0"
    --publish "${BIND_ADDR}:${LANGFLOW_PORT}:7860"
    --volume "${WS_DIR}:/app/langflow"
    --env "LANGFLOW_CONFIG_DIR=/app/langflow"
    # Without this flag Langflow puts the SQLite DB into the package directory
    # (/app/.venv/...), i.e. outside the mount — flows would be lost as soon
    # as the container is removed.
    --env "LANGFLOW_SAVE_DB_IN_CONFIG_DIR=true"
    --env "LANGFLOW_KNOWLEDGE_BASES_DIR=/app/langflow/knowledge_bases"
    --env "LANGFLOW_AUTO_LOGIN=${LANGFLOW_AUTO_LOGIN}"
    --health-cmd "curl -fsS http://localhost:7860/health || exit 1"
    --health-interval 10s
    --health-timeout 5s
    --health-retries 6
    --health-start-period 90s
  )

  if [ -n "${LANGFLOW_SUPERUSER:-}" ]; then
    run_args+=(--env "LANGFLOW_SUPERUSER=${LANGFLOW_SUPERUSER}")
  fi
  if [ -n "${LANGFLOW_SUPERUSER_PASSWORD:-}" ]; then
    run_args+=(--env "LANGFLOW_SUPERUSER_PASSWORD=${LANGFLOW_SUPERUSER_PASSWORD}")
  elif [ "$LANGFLOW_AUTO_LOGIN" != "true" ]; then
    # Without a password Langflow refuses to start (AUTO_LOGIN=false requires credentials).
    die "LANGFLOW_SUPERUSER_PASSWORD is not set (e.g. put it in mise.toml)."
  fi
  if [ -n "$LANGFLOW_CORS_ORIGINS" ]; then
    run_args+=(--env "LANGFLOW_CORS_ORIGINS=${LANGFLOW_CORS_ORIGINS}")
  fi
  if [ -n "$LANGFLOW_SSRF_ALLOWED_HOSTS" ]; then
    run_args+=(--env "LANGFLOW_SSRF_ALLOWED_HOSTS=${LANGFLOW_SSRF_ALLOWED_HOSTS}")
  fi

  printf 'Pulling image %s and starting container ...\n' "$IMAGE"
  docker run "${run_args[@]}" "$IMAGE" >/dev/null

  printf 'Langflow is starting. UI: %s\n' "$URL"
  printf 'Logs:  docker logs -f %s\n' "$CONTAINER_NAME"
  printf 'Workspace: %s\n' "$WS_DIR"
}

cmd_stop() {
  if ! container_exists; then
    printf 'Kein Container "%s" vorhanden.\n' "$CONTAINER_NAME"
    return 0
  fi
  printf 'Stopping container "%s" ...\n' "$CONTAINER_NAME"
  docker stop "$CONTAINER_NAME" >/dev/null
  docker rm "$CONTAINER_NAME" >/dev/null
  printf 'Stopped and removed. The workspace is preserved: %s\n' "$WS_DIR"
}

cmd_logs() {
  container_exists || die 'Container does not exist. Run "start" first.'
  local follow=(--follow) tail_lines=200
  while [ $# -gt 0 ]; do
    case "$1" in
      --no-follow) follow=() ;;
      --tail)
        shift
        tail_lines="${1:-200}"
        ;;
      *) die "Unknown option for logs: $1" ;;
    esac
    shift
  done
  docker logs "${follow[@]}" --tail "$tail_lines" "$CONTAINER_NAME"
}

cmd_status() {
  if ! container_exists; then
    printf 'Status: container "%s" does not exist (stopped).\n' "$CONTAINER_NAME"
    return 1
  fi
  docker ps --all --filter "name=^/${CONTAINER_NAME}$" \
    --format 'table {{.Names}}\t{{.Status}}\t{{.Ports}}'
  printf 'Image:     %s\n' "$(docker inspect -f '{{.Config.Image}}' "$CONTAINER_NAME")"
  printf 'Workspace: %s -> /app/langflow\n' "$WS_DIR"

  if container_running; then
    printf 'UI:        %s\n' "$URL"
    if curl -fsS --max-time 3 "$HEALTH_URL" >/dev/null 2>&1; then
      printf 'Health:    OK\n'
    else
      printf 'Health:    not reachable (still starting?)\n'
    fi
  fi
}

cmd_shell() {
  container_running || die 'Container is not running. Run "start" first.'
  docker exec --interactive --tty "$CONTAINER_NAME" bash 2>/dev/null ||
    docker exec --interactive --tty "$CONTAINER_NAME" sh
}

# --- Dispatch ----------------------------------------------------------------
case "${1:-}" in
  start) cmd_start ;;
  stop) cmd_stop ;;
  logs)
    shift
    cmd_logs "$@"
    ;;
  status) cmd_status ;;
  shell) cmd_shell ;;
  "" | -h | --help | help) usage ;;
  *)
    usage >&2
    die "Unknown command: $1"
    ;;
esac
