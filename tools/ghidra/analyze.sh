#!/usr/bin/env bash
# Import firmware/<ver>/flash.bin into a Ghidra project, auto-analyse it and
# export decompiled C.   Usage: tools/ghidra/analyze.sh [0108]
set -euo pipefail
VER=${1:-0108}
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
GHIDRA=${GHIDRA_HOME:-$(ls -d ~/opt/ghidra_* | sort | tail -1)}
PROJ=$ROOT/ghidra_project
OUT=$ROOT/firmware/$VER
mkdir -p "$PROJ"

"$GHIDRA/support/analyzeHeadless" "$PROJ" volca_modular \
    -import "$OUT/flash.bin" -overwrite \
    -processor ARM:LE:32:Cortex -cspec default \
    -loader BinaryLoader -loader-baseAddr 0x08000000 \
    -scriptPath "$ROOT/tools/ghidra" \
    -preScript SetupVolca.java \
    -postScript ApplySymbols.java \
    -postScript ExportDecompiled.java "$OUT/decompiled.c" \
    2>&1 | tee "$OUT/ghidra_headless.log" | grep -E "INFO  (SetupVolca|ApplySymbols|ExportDecompiled)|ERROR|Exception" || true
echo "project: $PROJ/volca_modular.gpr   C: $OUT/decompiled.c"
