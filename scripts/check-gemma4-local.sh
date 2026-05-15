#!/usr/bin/env bash
set -euo pipefail

MODEL="${STRUCTURE_GEMMA4_MODEL:-gemma4:e4b}"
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
result = post_json("/api/generate", {
    "model": model,
    "prompt": bench_prompt,
    "stream": False,
    "keep_alive": keep_alive,
    "options": {
        "num_ctx": 8192,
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
response_preview = result.get("response", "").strip()
if not response_preview:
    response_preview = "(native timing request returned no final text; OpenAI chat smoke test below verifies app output)"
print(f"response={response_preview}")
print(f"wall_seconds={wall_seconds:.2f}")
print(f"generated_tokens={eval_count}")
print(f"prompt_tokens={prompt_eval_count}")
print(f"decode_tokens_per_second={tokens_per_second:.2f}")
print(f"load_seconds={load_duration_ns / 1_000_000_000:.2f}")

chat = post_json("/v1/chat/completions", {
    "model": model,
    "messages": [
        {"role": "system", "content": "You are a concise local smoke test."},
        {"role": "user", "content": "Reply with: local chat ready"},
    ],
    "temperature": 0,
    "max_tokens": 16,
})

message = chat.get("choices", [{}])[0].get("message", {}).get("content", "").strip()
print(f"openai_chat_response={message}")
PY
