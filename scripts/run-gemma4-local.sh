#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
STATE_DIR="${ROOT_DIR}/.structure"
LOG_FILE="${STATE_DIR}/ollama.log"
PID_FILE="${STATE_DIR}/ollama.pid"

OLLAMA_HOST_VALUE="${OLLAMA_HOST:-127.0.0.1:11434}"
OLLAMA_BASE_URL="http://${OLLAMA_HOST_VALUE}"

mkdir -p "${STATE_DIR}"

if ! command -v ollama >/dev/null 2>&1; then
  echo "Ollama is not installed. Run scripts/setup-gemma4-local.sh to install it."
  exit 1
fi

is_up() {
  curl -fsS "${OLLAMA_BASE_URL}/api/tags" >/dev/null 2>&1
}

if is_up; then
  echo "Ollama is already running at ${OLLAMA_BASE_URL}"
  exit 0
fi

if [[ -f "${PID_FILE}" ]]; then
  old_pid="$(cat "${PID_FILE}")"
  if [[ -n "${old_pid}" ]] && kill -0 "${old_pid}" >/dev/null 2>&1; then
    echo "Ollama process ${old_pid} exists but is not responding yet."
  fi
fi

echo "Starting Ollama at ${OLLAMA_BASE_URL}"

if [[ "$(uname -s)" == "Darwin" ]] && command -v brew >/dev/null 2>&1 && [[ "${STRUCTURE_OLLAMA_NO_SERVICE:-0}" != "1" ]]; then
  launchctl setenv OLLAMA_HOST "${OLLAMA_HOST_VALUE}" >/dev/null 2>&1 || true
  launchctl setenv OLLAMA_KEEP_ALIVE "${OLLAMA_KEEP_ALIVE:-30m}" >/dev/null 2>&1 || true
  launchctl setenv OLLAMA_NO_CLOUD "${OLLAMA_NO_CLOUD:-true}" >/dev/null 2>&1 || true
  brew services start ollama >"${LOG_FILE}" 2>&1 || brew services restart ollama >"${LOG_FILE}" 2>&1
else
  (
    export OLLAMA_HOST="${OLLAMA_HOST_VALUE}"
    export OLLAMA_KEEP_ALIVE="${OLLAMA_KEEP_ALIVE:-30m}"
    export OLLAMA_NO_CLOUD="${OLLAMA_NO_CLOUD:-true}"
    exec ollama serve
  ) >"${LOG_FILE}" 2>&1 &

  echo $! > "${PID_FILE}"
fi

for _ in {1..60}; do
  if is_up; then
    echo "Ollama is ready at ${OLLAMA_BASE_URL}"
    exit 0
  fi
  sleep 1
done

echo "Ollama did not become ready. Last log lines:"
tail -40 "${LOG_FILE}" || true
exit 1
