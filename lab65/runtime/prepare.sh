#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
lab=../../dense_6x10/general_turbo64_lab
mkdir -p tmp results
sha256sum -c inputs.sha256
for name in vA vB;do
 if [[ ! -e "$name" ]];then
  mkdir "$name"
  cp -a "$lab"/*.cjs "$lab"/{package.json,engine,native,transfer} "$name/"
 fi
done
cmp vA/native/kap.node vB/native/kap.node
sha256sum vA/native/kap.node vB/native/kap.node
