#!/bin/bash
# Works in a new directory. No process or database from a solver is touched.
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE
export PYTHONDONTWRITEBYTECODE=1
python3 report.py
python3 workerruns.py
bash audit256/check.sh
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
gzip -dc logs/pairs.gz >"$tmp/pairs"
g++ -std=c++17 -O3 -DKAP_DERIVED_BOUNDS64=1 -Inative64 check.cpp -o "$tmp/proofs"
"$tmp/proofs" "$tmp/pairs" | cmp - logs/certificates
g++ -std=c++17 -O3 -Inative64 -shared -fPIC graph/oracle.cpp -o "$tmp/oracle.so"
here=$PWD
(cd "$tmp"; python3 "$here/graph/verify.py" "$here/graph/v1/train.err" "$here/graph/v1/blind.err")
echo 'Base proofs and graph certificates verified'
if [[ ${1:-} == --deep ]]; then
 g++ -std=c++17 -O3 -DKAP_DERIVED_BOUNDS64=1 -I../native audit.cpp -o "$tmp/replay"
 "$tmp/replay" "$tmp/again" <data/entered.in >"$tmp/replay.nodes"
 cmp "$tmp/replay.nodes" logs/audit.nodes
 cmp "$tmp/pairs" "$tmp/again"
 mkdir "$tmp/chain"
 tar -xzf gaps65.tar.gz -C "$tmp/chain"
 bash "$tmp/chain/check.sh"
 cmp "$tmp/chain/checked/gaps65_data.hpp" ../native/gaps65_data.hpp
 echo 'Complete transfer replay and offline chain certificates verified'
fi
