#!/usr/bin/env bash
# Build the application image and push it to Docker Hub.
# Usage: ./scripts/push.sh [version]     example: ./scripts/push.sh v1.0
set -euo pipefail
trap 'echo "ERROR: push.sh failed at line $LINENO" >&2' ERR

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

if [[ "$APP_IMAGE" == your-dockerhub-username/* ]]; then
  echo "ERROR: set APP_IMAGE in .env to <your-dockerhub-username>/sis-project-app" >&2
  exit 1
fi

VERSION="${1:-}"

echo "==> Building ${APP_IMAGE}:latest"
docker build -t "${APP_IMAGE}:latest" .

echo "==> Pushing ${APP_IMAGE}:latest"
docker push "${APP_IMAGE}:latest"

if [[ -n "$VERSION" ]]; then
  echo "==> Tagging and pushing ${APP_IMAGE}:${VERSION}"
  docker tag "${APP_IMAGE}:latest" "${APP_IMAGE}:${VERSION}"
  docker push "${APP_IMAGE}:${VERSION}"
fi

echo "Done: https://hub.docker.com/r/${APP_IMAGE}"
