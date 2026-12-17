#!/usr/bin/env bash
set -u
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT" || exit 1

TMP="$(mktemp -d)"
cleanup() { rm -rf "$TMP"; rm -f "$ROOT/tools/parity_cpp"; }
trap cleanup EXIT

echo "=== BUILD parity_cpp ==="
if g++ -std=c++17 -Wall -Wextra -pedantic -g -fsanitize=address,undefined \
  tools/parity_cpp.cpp src/umkm.cpp src/ranking.cpp src/m1.cpp src/m2.cpp src/scoring.cpp src/sort_search.cpp \
  -o tools/parity_cpp; then
  echo "BUILD: PASS"
else
  echo "BUILD: FAIL"
  exit 1
fi

echo "=== RUN parity_cpp ==="
if ./tools/parity_cpp tests/parity/vectors.json data/dataset_synthetic.csv > "$TMP/cpp_out.txt" 2> "$TMP/cpp_err.txt"; then
  echo "RUN_CPP: PASS"
else
  echo "RUN_CPP: FAIL"
  cat "$TMP/cpp_err.txt"
  exit 1
fi

echo "=== CPP OUTPUT (ringkas) ==="
grep -n "===VECTOR:\|NOTE:\|RANKED_COUNT:\|RANK" "$TMP/cpp_out.txt" | head -n 60

echo "=== RUN parity JS (Node) ==="
if node tests/parity/run_parity.js "$TMP/cpp_out.txt"; then
  echo "RUN_JS: PASS"
else
  echo "RUN_JS: FAIL"
  exit 1
fi

echo "=== RUN check_web_dataset (Node, window.DATASET_CSV) ==="
if node tests/parity/check_web_dataset.js; then
  echo "CHECK_WEB_DATASET: PASS"
else
  echo "CHECK_WEB_DATASET: FAIL"
  exit 1
fi
