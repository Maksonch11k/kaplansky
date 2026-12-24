#!/bin/sh
# One compute node, one state directory. Use a separate copy on Linux.
set -eu
cd "$(dirname "$0")"
export KAP_KNOWLEDGE_RAM="${KAP_KNOWLEDGE_RAM:-full}"
export KAP_REQUIRE_NATIVE=1
if ! node -e "const x=require('./native/kap.node');if(!x.blocks73||x.cosets72!==1||x.lazy72!==1||!x.prefix72||x.hierarchy7!==1||x.denseTraining67!==1||!x.dense67||!x.walk66||!x.iso66||!x.reprove||!x.teach||!x.hints||!x.refine)process.exit(1)" 2>/dev/null; then
  node build.cjs
fi
exec node start.cjs "$@"
