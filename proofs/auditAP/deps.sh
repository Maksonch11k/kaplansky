#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
export TMPDIR="$(mktemp -d)"
export PYTHONDONTWRITEBYTECODE=1
unset PYTHONOPTIMIZE SEC
log="$TMPDIR/deps.log"
echo "Audit log $log"
cd ..
{
    python3 -B geometry64/check.py
    python3 -B noCommon/check.py
    for d in four five rectangle long three nonEA;do
        echo "### $d"
        bash "$d/check.sh"
    done
    echo '### six'
    ( cd six; sha256sum --quiet -c manifest.sha256
      python3 -B - <<'PY'
from pathlib import Path
assert {p.name for p in Path("logs").glob("*.log")}=={f"{i}.log"for i in range(2,8)}
for i in range(2,8):
    a,b=Path(f"logs/{i}.log").read_text().splitlines()
    t=a.split('|')[1].split()
    assert t[:2]==[str(i),'complete'] and int(t[4])==0 and sum(map(int,t[6:]))==int(t[2])
    assert b=='shorts 0'
    print(i,t[2])
PY
    )
    echo '### center'
    ( cd unique; sha256sum --quiet -c frozen63.sha256
      g++ -std=c++17 -O3 -Ifrozen63 single.cpp -o "$TMPDIR/center"
      "$TMPDIR/center"
    )
    echo '### adjacent'
    bash adjacent/check.sh
    echo 'ALL_DONE'
} >"$log" 2>&1

tail -n1 "$log"
