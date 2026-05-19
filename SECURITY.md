# Security Policy

Structure executes user-written code locally for practice problems. Please be
careful when changing sandboxing, process execution, local file access, or LLM
request handling.

## Reporting Vulnerabilities

Please do not open a public issue for a suspected vulnerability. Use GitHub's
private vulnerability reporting for the public repository when available.

## Scope

Security-sensitive areas include:

- C++ and Python subprocess execution
- temporary file and directory handling
- local SQLite persistence
- local LLM endpoint configuration
- scripts that start or configure Ollama
