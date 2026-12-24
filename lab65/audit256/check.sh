#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
case ${1:-} in ''|--full) ;; *) exit 2 ;; esac
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
sha256sum --quiet -c manifest.sha256
nice -n18 python3 -B select_cases.py >"$d/selected.in"
cmp selected.in "$d/selected.in"
nice -n18 python3 -B verify_ids.py selected.in echo.jsonl rules
if [[ ${1:-} == --full ]]; then
    nice -n18 g++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-pie -no-pie -fno-omit-frame-pointer -Inative dump.cpp -o "$d/dump"
    status=0
    nice -n18 "$d/dump" 1 <selected.in >"$d/echo.jsonl" 2>"$d/rules" || status=$?
    test "$status" = 1
    cmp rules "$d/rules"
    nice -n18 python3 -B verify_ids.py selected.in "$d/echo.jsonl" "$d/rules"
fi
nice -n18 python3 -B check.py rules | tee "$d/checked.log"
cmp checked.log "$d/checked.log"
