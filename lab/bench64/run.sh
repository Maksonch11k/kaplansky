#!/bin/bash
set -eu
cd "$(dirname "$0")"
command -v node >/dev/null
export NODE_NO_WARNINGS=1 KAP_REQUIRE_NATIVE=1
exec nice -n18 taskset -c "${CPUS:-1,4,7}" node bench.cjs "$@"
