#!/bin/bash
set -euo pipefail
export SUITE=stars ONE_PACKET=1 PHASES=stream KAP_PROJECT65=0 KAP_JOINT=1 LIMIT=256
nice -n18 taskset -c 11 node suite.cjs >stars30.validation
KAP_CLOSURES65=0 KAP_MINING65=0 bash launch.sh vA30 online >stars30-A.log 2>stars30-A.err
KAP_CLOSURES65=1 KAP_MINING65=2 bash launch.sh joint30 online >stars30-joint.log 2>stars30-joint.err
nice -n18 taskset -c 11 python3 stars.py 256 stars30-A.log stars30-joint.log >stars30-all.txt
nice -n18 taskset -c 11 python3 report.py stars30-A.log stars30-joint.log >stars30-timing.txt
