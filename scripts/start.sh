#!/usr/bin/env bash
# Start the Student Information System: network, volume, PostgreSQL, app.
# Safe to run more than once (idempotent).
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR/.."

if [[ ! -f .env ]]; then
  echo "ERROR: .env not found. Run: cp .env.example .env" >&2
  exit 1
fi
set -a
# shellcheck source=/dev/null
source .env
set +a

STARTED_OK=false
cleanup() {
  if [[ "$STARTED_OK" != "true" ]]; then
    echo "Start failed. Removing containers from this run (volume is kept)." >&2
    docker rm -f "$APP_CONTAINER" "$DB_CONTAINER" >/dev/null 2>&1 || true
  fi
}
trap cleanup EXIT

echo "==> Network: $NETWORK_NAME"
if ! docker network inspect "$NETWORK_NAME" >/dev/null 2>&1; then
  docker network create "$NETWORK_NAME" >/dev/null
fi

echo "==> Volume: $VOLUME_NAME"
if ! docker volume inspect "$VOLUME_NAME" >/dev/null 2>&1; then
  docker volume create "$VOLUME_NAME" >/dev/null
fi

echo "==> PostgreSQL container: $DB_CONTAINER"
db_running="$(docker inspect -f '{{.State.Running}}' "$DB_CONTAINER" 2>/dev/null || echo false)"
if [[ "$db_running" != "true" ]]; then
  docker rm -f "$DB_CONTAINER" >/dev/null 2>&1 || true
  docker run -d --name "$DB_CONTAINER" --network "$NETWORK_NAME" \
    -e POSTGRES_USER -e POSTGRES_PASSWORD -e POSTGRES_DB \
    -v "$VOLUME_NAME":/var/lib/postgresql \
    postgres:latest >/dev/null
fi

echo "==> Waiting for PostgreSQL to accept connections"
ready=false
for _ in $(seq 1 30); do
  if docker exec "$DB_CONTAINER" pg_isready -h 127.0.0.1 -p 5432 \
      -U "$POSTGRES_USER" -d "$POSTGRES_DB" >/dev/null 2>&1; then
    ready=true
    break
  fi
  sleep 2
done
if [[ "$ready" != "true" ]]; then
  echo "ERROR: PostgreSQL was not ready after 60 seconds." >&2
  docker logs --tail 20 "$DB_CONTAINER" >&2 || true
  exit 1
fi

echo "==> Building application image: ${APP_IMAGE}:${APP_TAG}"
docker build -t "${APP_IMAGE}:${APP_TAG}" .

echo "==> Application container: $APP_CONTAINER"
docker rm -f "$APP_CONTAINER" >/dev/null 2>&1 || true
docker run -d --name "$APP_CONTAINER" --network "$NETWORK_NAME" \
  -e DB_HOST -e DB_PORT -e POSTGRES_USER -e POSTGRES_PASSWORD -e POSTGRES_DB \
  "${APP_IMAGE}:${APP_TAG}" >/dev/null

STARTED_OK=true
echo "System is up. Check it with: ./scripts/status.sh"
