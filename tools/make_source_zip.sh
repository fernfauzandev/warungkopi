#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
OUT="${1:-/tmp/K13_UAS_Praktik_SourceCode.zip}"
mkdir -p "$(dirname "$OUT")"
rm -f "$OUT"
git archive --format=zip --output="$OUT" HEAD
# Also include tracked-in-working-tree? git archive uses HEAD. Warn if dirty.
echo "ZIP: $OUT"
echo "=== unzip -l ==="
unzip -l "$OUT"
