#!/bin/bash
set -euo pipefail
export SUITE=stars ONE_PACKET=1 PHASES=stream KAP_PROJECT65=0 KAP_JOINT=1 LIMIT=256
nice -n18 taskset -c 11 node suite.cjs >rev30.validation
cmp stars30.validation rev30.validation
KAP_CLOSURES65=1 KAP_MINING65=2 bash launch.sh joint30 online >rev30-joint.log 2>rev30-joint.err
KAP_CLOSURES65=0 KAP_MINING65=0 bash launch.sh vA30 online >rev30-A.log 2>rev30-A.err
nice -n18 taskset -c 11 python3 stars.py 256 rev30-A.log rev30-joint.log >rev30-all.txt
nice -n18 taskset -c 11 python3 report.py rev30-A.log rev30-joint.log >rev30-timing.txt
