#!/usr/bin/env bash
set -euo pipefail

MODEL="${STRUCTURE_GEMMA4_MODEL:-gemma4:e2b}"
OLLAMA_HOST_VALUE="${OLLAMA_HOST:-127.0.0.1:11434}"
OLLAMA_BASE_URL="http://${OLLAMA_HOST_VALUE}"
KEEP_ALIVE="${STRUCTURE_LLM_KEEP_ALIVE:-1h}"
BENCH_PROMPT="${STRUCTURE_BENCH_PROMPT:-In four concise bullet points, explain how a C++ interview candidate should approach a sliding window problem.}"

python3 - "$OLLAMA_BASE_URL" "$MODEL" "$BENCH_PROMPT" "$KEEP_ALIVE" <<'PY'
import json
import sys
import time
import urllib.error
import urllib.request

base_url, model, bench_prompt, keep_alive = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]

def post_json(path, payload, timeout=180):
    request = urllib.request.Request(
        f"{base_url}{path}",
        data=json.dumps(payload).encode("utf-8"),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    try:
        with urllib.request.urlopen(request, timeout=timeout) as response:
            return json.loads(response.read().decode("utf-8"))
    except urllib.error.HTTPError as exc:
        print(exc.read().decode("utf-8", errors="replace"), file=sys.stderr)
        raise

started = time.time()
result = post_json("/api/chat", {
    "model": model,
    "messages": [
        {"role": "system", "content": "Final answer only. Do not include reasoning or thinking."},
        {"role": "user", "content": bench_prompt},
    ],
    "stream": False,
    "think": False,
    "keep_alive": keep_alive,
    "options": {
        "num_ctx": 4096,
        "temperature": 0.2,
        "num_predict": 96,
    },
})

wall_seconds = max(time.time() - started, 0.001)
eval_count = result.get("eval_count") or 0
eval_duration_ns = result.get("eval_duration") or 0
load_duration_ns = result.get("load_duration") or 0
prompt_eval_count = result.get("prompt_eval_count") or 0

tokens_per_second = 0.0
if eval_count and eval_duration_ns:
    tokens_per_second = eval_count / (eval_duration_ns / 1_000_000_000)

print(f"model={model}")
print(f"keep_alive={keep_alive}")
response_preview = result.get("message", {}).get("content", "").strip()
print(f"response={response_preview}")
print(f"wall_seconds={wall_seconds:.2f}")
print(f"generated_tokens={eval_count}")
print(f"prompt_tokens={prompt_eval_count}")
print(f"decode_tokens_per_second={tokens_per_second:.2f}")
print(f"load_seconds={load_duration_ns / 1_000_000_000:.2f}")

app_chat_started = time.time()
chat = post_json("/api/chat", {
    "model": model,
    "messages": [
        {"role": "system", "content": "You are a strict technical interviewer. Final answer only. Respond in 4 concise bullets or fewer."},
        {"role": "user", "content": "Mode: Interview\nProblem: Two Sum (Easy)\nPattern: hash map complement\nExpected complexity: O(n) time, O(n) space\n\nGive one level-1 hint without the full solution."},
    ],
    "stream": False,
    "think": False,
    "keep_alive": keep_alive,
    "options": {
        "num_ctx": 4096,
        "temperature": 0.2,
        "num_predict": 128,
    },
}, timeout=10)

message = chat.get("message", {}).get("content", "").strip()
print(f"native_chat_seconds={time.time() - app_chat_started:.2f}")
print(f"native_chat_response={message}")
PY
