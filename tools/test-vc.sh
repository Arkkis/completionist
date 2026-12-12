#!/bin/bash
# tools/test-vc.sh [seconds-until-pause] -- the plugin beside coopvc.asi in one headless Vice City 1.0 game (the co-op repo's runner):
# the plugin opens the pause menu after N s and our page 5 s after it shows (P100_SHOW=N); screenshots of the Xvfb display to
# build/test/vc-pause.png and build/test/vc-page.png; P100_SUB=N also opens import list N (vc-sub.png), P100_FAKE=1 marks cars in
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-/data/Projects/gtavc-coop-asi}
disp=${P100_DISPLAY:-:93}
wait=${1:-40}
mkdir -p "$here/build/test"
cd "$coop"
ASI_EXTRA="$here/build/gtavc-100.asi" core/tools/asi-run.sh -t $((wait + 120)) -n p100vc -d $disp COOP_AUTOSTART=1 COOP_SKIPINTRO=1 COOP_DROPMISSION=intro P100_SHOW=$wait ${P100_SUB:+P100_SUB=$P100_SUB} ${P100_FAKE:+P100_FAKE=$P100_FAKE} &
run=$!
sleep 5
logdir=$coop/gameasivc/run/p100vc
for i in $(seq $((wait + 100))); do log=$(find "$logdir" -name gtavc-100.log 2>/dev/null | head -1); grep -qs "menu page in" "$log" && break; sleep 1; done
sleep 1
DISPLAY=$disp import -window root "$here/build/test/vc-pause.png"
sleep 6
DISPLAY=$disp import -window root "$here/build/test/vc-page.png"
if [ -n "$P100_SUB" ]; then sleep 5; DISPLAY=$disp import -window root "$here/build/test/vc-sub.png"; fi
kill $run 2>/dev/null || true; wait $run 2>/dev/null || true
cp "$log" "$here/build/test/"
echo "$here/build/test/vc-pause.png $here/build/test/vc-page.png"
