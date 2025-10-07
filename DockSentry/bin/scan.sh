#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CPP_BIN="$ROOT/cpp-core/build/docksentry"
OUT="$ROOT/docksentry_report.json"

# build binary if missing (best-effort)
if [[ ! -x "$CPP_BIN" ]]; then
  echo "C++ binary not found, attempting to build..."
  (cd "$ROOT/cpp-core" && mkdir -p build && cd build && cmake .. && make)
fi

# run scan
echo "Running docksentry scan..."
"$CPP_BIN" "$OUT"

# basic desktop notification (Linux with notify-send)
# you can comment this if not available
if command -v notify-send >/dev/null 2>&1; then
  # find worst score
  worst=$(jq 'map(.score) | min' "$OUT" 2>/dev/null || echo "null")
  if [[ "$worst" != "null" && "$worst" -lt 60 ]]; then
    notify-send "DockSentry" "Low security score detected: $worst"
  fi
fi

echo "Report saved to $OUT"
