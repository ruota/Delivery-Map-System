#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
ROOT_DIR=$(cd "${SCRIPT_DIR}/.." && pwd)
COMPOSE_YML="${ROOT_DIR}/docker-compose.yml"

# Find docker compose command
if command -v docker-compose >/dev/null 2>&1; then
  DC="docker-compose"
elif command -v docker >/dev/null 2>&1; then
  DC="docker compose"
else
  echo "Docker not found. Install Docker and try again." >&2
  exit 1
fi

echo "[1/4] Downloading OSM data if missing..."
"${SCRIPT_DIR}/init_osrm_data.sh"

echo "[2/4] Building and starting containers..."
${DC} -f "${COMPOSE_YML}" up -d --build

echo "[3/4] Waiting for Postgres to become healthy..."
for i in {1..30}; do
  if ${DC} -f "${COMPOSE_YML}" exec -T db pg_isready -U delivery -d delivery >/dev/null 2>&1; then
    break
  fi
  sleep 2
  if [ "$i" -eq 30 ]; then
    echo "Postgres not ready after 60s" >&2
    exit 1
  fi
done

echo "[4/4] Installing seed dependencies and populating demo DB..."
python3 -m pip install --user -r "${SCRIPT_DIR}/requirements.txt"
python3 "${SCRIPT_DIR}/seed_fake_data.py"

echo "Bootstrap complete. Frontend: http://localhost:5001  |  API: http://localhost:8081/assign_order"
