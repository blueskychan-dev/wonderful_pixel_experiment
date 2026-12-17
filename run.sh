#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

if [[ -z "${WONDERFUL_FHS:-}" && -f "${ROOT_DIR}/shell.nix" ]] && command -v nix-shell >/dev/null 2>&1; then
    cmd="$(printf '%q' "${ROOT_DIR}/build.sh")"
    for arg in "$@"; do
        cmd+=" $(printf '%q' "${arg}")"
    done
    exec nix-shell "${ROOT_DIR}/shell.nix" --run "${cmd}"
fi

exec "${ROOT_DIR}/build.sh" "$@"
