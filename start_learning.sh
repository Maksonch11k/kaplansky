#!/bin/sh
set -eu
cd "$(dirname "$0")"
export KAP_CLOSURES65=1 KAP_MINING65=2
exec sh start_cluster.sh "$@"
