#!/bin/bash
set -euo pipefail
export KAP_REQUIRE_NATIVE=1 KAP_ENUMERATE=1 NODE_NO_WARNINGS=1 KAP_DISABLE_ARCHIVE=0 KAP_JOINT=0
if [[ ${SUITE:-old} == stars ]];then export KAP_JOINT=1;fi
mkdir -p tmp
d=$(mktemp -d tmp/trial-XXXXXX)
for phase in ${PHASES:-stream replay}; do
 nice -n18 taskset -c 11 node phase.cjs "$1" "$2" "${d#tmp/}" "$phase"
done
