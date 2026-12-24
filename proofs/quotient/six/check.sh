#!/usr/bin/env bash
set -euo pipefail
unset PYTHONOPTIMIZE
cd "$(dirname "$0")"
bash nine/check.sh
bash eight/check.sh
python3 -B glue.py |cmp - expected_glue
python3 -B swaps.py
