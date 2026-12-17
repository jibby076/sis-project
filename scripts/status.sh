#!/usr/bin/env bash
# Show the state of the containers, network and volume.
set -euo pipefail
trap 'echo "Error: status.sh failed at line $LINENO" >&2' ERR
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

echo "== Containers =="
docker ps -a \
  --filter "name=^${DB_CONTAINER}\$" \
  --filter "name=^${APP_CONTAINER}\$" \
  --format 'table {{.Names}}\t{{.Status}}\t{{.Image}}'

echo
echo "== Network =="
if docker network inspect "$NETWORK_NAME" >/dev/null 2>&1; then
  echo "$NETWORK_NAME: present"
else
  echo "$NETWORK_NAME: missing"
fi

echo
echo "== Volume =="
if docker volume inspect "$VOLUME_NAME" >/dev/null 2>&1; then
  echo "$VOLUME_NAME: present"
else
  echo "$VOLUME_NAME: missing"
fi

echo
echo "== Database =="
if docker exec "$DB_CONTAINER" pg_isready -h 127.0.0.1 -p 5432 \
    -U "$POSTGRES_USER" -d "$POSTGRES_DB" 2>/dev/null; then
  :
else
  echo "PostgreSQL is not reachable."
fi
