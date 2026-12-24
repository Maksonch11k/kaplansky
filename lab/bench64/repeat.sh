#!/bin/bash
set -eu
cd "$(dirname "$0")"
python3 prepare.py
out=$(mktemp -d "$PWD/results-XXXXXX")
for v in 62 64; do
  for w in 1 3; do LOG="$out/matrix-$v-$w" bash run.sh "$v" "$w" 0 5x12 4 0 2 >> "$out/matrix.jsonl";done
  LOG="$out/wide$v" bash run.sh "$v" 2 1 6x10 6 >> "$out/wide.jsonl"
  LOG="$out/queue$v" bash run.sh "$v" 2 1 6x10 6 14000 >> "$out/queue.jsonl"
  HISTORY=1 LOG="$out/history$v" bash run.sh "$v" 2 1 6x10 6 >> "$out/history.jsonl"
done
PACKET=8000 LOG="$out/cap64" bash run.sh 64 1 1 6x10 19 > "$out/cap64.jsonl"
python3 read.py "$out"/*.jsonl
python3 phases.py "$out"/*.json
