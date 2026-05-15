#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MODEL_PROFILE="${STRUCTURE_MODEL_PROFILE:-balanced}"
REQUESTED_MODEL="${STRUCTURE_GEMMA4_MODEL:-auto}"
OLLAMA_HOST_VALUE="${OLLAMA_HOST:-127.0.0.1:11434}"
OLLAMA_BASE_URL="http://${OLLAMA_HOST_VALUE}"
OPENAI_ENDPOINT="${STRUCTURE_LLM_ENDPOINT:-${OLLAMA_BASE_URL}/v1/chat/completions}"
KEEP_ALIVE="${STRUCTURE_LLM_KEEP_ALIVE:-1h}"

mem_gb() {
  if command -v sysctl >/dev/null 2>&1; then
    local bytes
    bytes="$(sysctl -n hw.memsize 2>/dev/null || true)"
    if [[ -n "${bytes}" ]]; then
      python3 - "$bytes" <<'PY'
import sys
print(int(int(sys.argv[1]) / 1024 / 1024 / 1024))
PY
      return
    fi
  fi
  echo 0
}

select_model() {
  local gb="$1"
  if [[ "${REQUESTED_MODEL}" != "auto" ]]; then
    echo "${REQUESTED_MODEL}"
    return
  fi

  case "${MODEL_PROFILE}" in
    quality)
      if (( gb >= 48 )); then
        echo "gemma4:26b"
      else
        echo "gemma4:e4b"
      fi
      ;;
    speed)
      if (( gb >= 16 )); then
        echo "gemma4:e4b"
      else
        echo "gemma4:e2b"
      fi
      ;;
    balanced|*)
      if (( gb >= 24 )); then
        echo "gemma4:e4b"
      else
        echo "gemma4:e2b"
      fi
      ;;
  esac
}

install_ollama_if_needed() {
  if command -v ollama >/dev/null 2>&1; then
    return
  fi

  if ! command -v brew >/dev/null 2>&1; then
    echo "Ollama is not installed and Homebrew is not available."
    echo "Install Ollama from https://ollama.com/download, then rerun this script."
    exit 1
  fi

  echo "Installing Ollama with Homebrew..."
  brew install ollama
}

configure_structure_database() {
  if ! command -v sqlite3 >/dev/null 2>&1; then
    return
  fi

  local model="$1"
  local candidates=(
    "${HOME}/Library/Application Support/LocalFirst/Structure/structure.sqlite"
    "${HOME}/Library/Application Support/Structure/structure.sqlite"
  )

  for db in "${candidates[@]}"; do
    if [[ -f "${db}" ]]; then
      echo "Updating Structure settings in ${db}"
      sqlite3 "${db}" \
        "INSERT INTO settings(key, value) VALUES('llm_endpoint', '${OPENAI_ENDPOINT}') ON CONFLICT(key) DO UPDATE SET value=excluded.value;" \
        "INSERT INTO settings(key, value) VALUES('llm_model', '${model}') ON CONFLICT(key) DO UPDATE SET value=excluded.value;" \
        "INSERT INTO settings(key, value) VALUES('llm_temperature', '0.4') ON CONFLICT(key) DO UPDATE SET value=excluded.value;" \
        "INSERT INTO settings(key, value) VALUES('llm_max_tokens', '512') ON CONFLICT(key) DO UPDATE SET value=excluded.value;" \
        "INSERT INTO settings(key, value) VALUES('llm_timeout_ms', '120000') ON CONFLICT(key) DO UPDATE SET value=excluded.value;" \
        "INSERT INTO settings(key, value) VALUES('llm_keep_alive', '${KEEP_ALIVE}') ON CONFLICT(key) DO UPDATE SET value=excluded.value;" \
        "INSERT INTO settings(key, value) VALUES('llm_warmup_on_start', 'true') ON CONFLICT(key) DO UPDATE SET value=excluded.value;"
    fi
  done
}

gb="$(mem_gb)"
model="$(select_model "${gb}")"

echo "Detected memory: ${gb} GiB"
echo "Selected Gemma 4 model: ${model}"
echo "Ollama endpoint: ${OPENAI_ENDPOINT}"
echo "Keep alive: ${KEEP_ALIVE}"

install_ollama_if_needed

"${ROOT_DIR}/scripts/run-gemma4-local.sh"

echo "Pulling ${model}. This can take a while the first time."
ollama pull "${model}"

configure_structure_database "${model}"

echo "Warming and benchmarking ${model}..."
STRUCTURE_GEMMA4_MODEL="${model}" STRUCTURE_LLM_KEEP_ALIVE="${KEEP_ALIVE}" "${ROOT_DIR}/scripts/check-gemma4-local.sh"

cat <<EOF

Gemma 4 local setup complete.

Structure settings:
  endpoint: ${OPENAI_ENDPOINT}
  model:    ${model}
  keepalive:${KEEP_ALIVE}

To use a different model:
  STRUCTURE_GEMMA4_MODEL=gemma4:26b scripts/setup-gemma4-local.sh

To start only the local server:
  scripts/run-gemma4-local.sh
EOF
