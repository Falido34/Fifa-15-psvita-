#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
export VITART_JOINT256=1 VITART_GXM_SHADER_DEPTH=1 VITART_SPV_DIR="$PWD/build/headless-run/shaders-joint256-vdp-vfrc-depth" VITART_HEADLESS_EBOOT="$PWD/build/headless-run/libvt_eboot.quiet.so" VITART_PERF_RENDERED=1 VITART_PERF_UNCAP_AFTER=2100 VITART_VK_DUMP=2040 VITART_VK_DUMP_DE=2040 VITART_VK_DUMP_ATE=2040
export VITART_INPUT_QUADROS=1 VITART_INPUT='16000:8:450,20000:8:450,24000:8:450,28000:4000:400'
for mode in baseline-paced quiet-paced; do
 if [ "$mode" = baseline-paced ]; then export VITART_MATRIX_WATCH=1; else unset VITART_MATRIX_WATCH; fi
 set +e
 scripts/test_headless.sh 55 > "reports/perf-fc/$mode.stdout" 2>&1
 rc=$?
 set -e
 cp build/headless-run/vitart.log "reports/perf-fc/$mode.log"
 [ ! -f build/headless-run/vkframe_02040.ppm ] || mv build/headless-run/vkframe_02040.ppm "reports/perf-fc/$mode.ppm"
 echo "$mode rc=$rc"
 grep 'PERF_RENDER' "reports/perf-fc/$mode.log" | tail -5 || true
done