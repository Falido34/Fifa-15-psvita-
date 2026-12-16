#!/usr/bin/env bash
set -u
cd "$(dirname "$0")/.."
mode=${1:?uso: scripts/bench_fifa15_unlocked.sh NOME_DO_TESTE}; duration=${2:-55}
root="$PWD"; run="$root/build/headless-run"; report="$root/reports/unlocked-fps-ab"
mkdir -p "$report"
opt="$run/data/vitart_options.ini"
backup=$(mktemp)
cp "$opt" "$backup"
restore(){ cp "$backup" "$opt"; rm -f "$backup"; }
trap restore EXIT HUP INT TERM
if grep -q '^fps_limite=' "$opt"; then sed -i 's/^fps_limite=.*/fps_limite=0/' "$opt"; else printf '\nfps_limite=0\n' >> "$opt"; fi
export VITART_JOINT256=1 VITART_GXM_SHADER_DEPTH=1
export VITART_SPV_DIR="$run/shaders-joint256-vdp-vfrc-depth"
export VITART_HEADLESS_EBOOT="$run/libvt_eboot.quiet.so"
export VITART_PERF_RENDERED=1 VITART_FPS_LIMITE=0 VITART_PERF_AB=1
export VITART_INPUT_QUADROS=1
export VITART_INPUT='16000:8:450,20000:8:450,24000:8:450,28000:4000:400,32000:4000:400,36000:4000:400,40000:4000:400,44000:4000:400,48000:4000:400,53000:8:400,57000:4000:400,61000:4000:400,72000:4000:400,75000:4000:400,78000:4000:400,81000:4000:400,84000:4000:400,87000:4000:400,90000:4000:400,94000:4000:400,98000:4000:400,102000:4000:400,106000:4000:400,110000:4000:400,114000:8:400,118000:8:400,125000:4000:400,130000:4000:400'
export VITART_VK_DUMP=99999999 VITART_VK_DUMP_DE=99999999 VITART_VK_DUMP_ATE=99999999
unset VITART_MATRIX_WATCH VITART_PERF_LEGACY VITART_PERF_UNCAP_AFTER
set +e
scripts/test_headless.sh "$duration" > "$report/$mode.stdout" 2>&1
rc=$?
set -e
cp "$run/vitart.log" "$report/$mode.log"
printf '%s exit=%s configured_fps_limite=0\n' "$mode" "$rc" | tee "$report/$mode.result"
grep -E 'limite FPS=|PERF_RENDER|widescreen nativo|SHADER_AUDIT' "$report/$mode.log" | tail -36 | tee -a "$report/$mode.result" || true