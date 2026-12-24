#!/bin/bash
set -eu
cd "$(dirname "$0")"
sha256sum -c frozen63.sha256
python3 -B catalog.py
python3 -B tasks.py
python3 -B check.py dup
g++ -std=c++17 -O3 -Ifrozen63 residual.cpp -o residual
python3 -B runner.py ./residual r2.txt replay.log "${1:-1}" 600
python3 -B - <<'PY'
from pathlib import Path
from check import *
def results(f):
 lines=[a.split()for a in open(f)]
 assert all(len(a)==9 and a[1]=='2' and a[6:8]==['0','0'] for a in lines)
 return sorted(a[:8]for a in lines)
assert results('replay.log')==results('r2.log')
PY
python3 -B header.py
g++ -O3 -std=c++17 validate.cpp -o validate
./validate <checked.txt
python3 -B fast.py
g++ -O3 -std=c++17 validatefast.cpp -o validatefast
./validatefast <checked.txt

