#!/usr/bin/env bash

set -euo pipefail

cd "$(dirname "$0")/.."

case "${1:-}" in
    "")
        args=(-i)
        ;;
    --check)
        args=(--dry-run --Werror)
        ;;
    *)
        echo "Usage: $0 [--check]" >&2
        exit 1
        ;;
esac

find Source \
    -type f \
    \( -name '*.cpp' -o -name '*.hpp' \
       -o -name '*.c' -o -name '*.h' \) \
    -exec clang-format "${args[@]}" {} +

echo "Success."
