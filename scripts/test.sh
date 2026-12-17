#!/usr/bin/env bash
# Run the unit and integration tests inside the running application container.
# Usage: ./scripts/test.sh [unit|integration]
set -euo pipefail
trap 'echo "ERROR: test.sh failed at line $LINENO" >&2' ERR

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

running="$(docker inspect -f '{{.State.Running}}' "$APP_CONTAINER" 2>/dev/null || echo false)"
if [[ "$running" != "true" ]]; then
  echo "ERROR: container '$APP_CONTAINER' is not running. Start it with ./scripts/start.sh" >&2
  exit 1
fi

docker exec "$APP_CONTAINER" sis_tests "$@"
