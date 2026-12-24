#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
python3 -B check.py
case "${1:-}" in
 "") exit 0;;
 --inputs) export SEEDS_ONLY=1;bash reproduce_double.sh;;
 --full) unset SEEDS_ONLY;bash reproduce_double.sh;bash reproduce_lone.sh;;
 *) echo "Use check.sh [--inputs | --full]" >&2;exit 2;;
esac
