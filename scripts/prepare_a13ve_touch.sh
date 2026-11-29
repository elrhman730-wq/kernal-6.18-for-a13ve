#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
KERNEL="${1:-$ROOT/linux}"
exec bash "$ROOT/scripts/prepare_a13ve_touchscreen.sh" "$KERNEL"
