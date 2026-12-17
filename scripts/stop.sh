#!/usr/bin/env bash
# Stop the system: remove containers and network. The data volume is kept.
set -euo pipefail
trap 'echo "ERROR: stop.sh failed at line $LINENO" >&2' ERR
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

for name in "$APP_CONTAINER" "$DB_CONTAINER"; do
  if docker inspect "$name" >/dev/null 2>&1; then
    echo "==> Removing container: $name"
    docker rm -f "$name" >/dev/null
  fi
done

if docker network inspect "$NETWORK_NAME" >/dev/null 2>&1; then
  echo "==> Removing network: $NETWORK_NAME"
  docker network rm "$NETWORK_NAME" >/dev/null
fi

echo "Stopped. Data volume '$VOLUME_NAME' was kept."
