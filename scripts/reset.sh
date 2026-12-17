#!/usr/bin/env bash
# Remove everything: containers, network and the data volume.
# WARNING: this deletes all stored students. Use -y to skip the question.
set -euo pipefail
trap 'echo "ERROR: reset.sh failed at line $LINENO" >&2' ERR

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

if [[ "${1:-}" != "-y" && -t 0 ]]; then
  read -r -p "This deletes ALL data in volume '$VOLUME_NAME'. Continue? [y/N] " answer
  if [[ "$answer" != "y" && "$answer" != "Y" ]]; then
    echo "Aborted."
    exit 0
  fi
fi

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

if docker volume inspect "$VOLUME_NAME" >/dev/null 2>&1; then
  echo "==> Removing volume: $VOLUME_NAME"
  docker volume rm "$VOLUME_NAME" >/dev/null
fi

echo "Reset complete. Start again with: ./scripts/start.sh"
