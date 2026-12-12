#!/bin/bash
# tools/test-iii.sh [seconds-until-shot] -- the plugin beside coop3.asi in one headless 1.0 game (the co-op repo's runner),
# the checklist shown from the start (P100_SHOW=1), a screenshot of the Xvfb display to build/test/shot.png
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-/data/Projects/gta3-coop-asi}
disp=${P100_DISPLAY:-:91}
wait=${1:-45}
cd "$coop"
ASI_EXTRA="$here/build/gta3-100.asi" core/tools/asi-run.sh -t $((wait + 15)) -n p100 -d $disp COOP_AUTOSTART=1 P100_SHOW=1 &
run=$!
sleep "$wait"
DISPLAY=$disp import -window root "$here/build/test/shot.png"
wait $run || true
cp "$coop/gameasi/run/p100/gta3-100.log" "$here/build/test/" 2>/dev/null || find "$coop/gameasi/run/p100" -name 'gta3-100.log' -exec cp {} "$here/build/test/" \;
echo "$here/build/test/shot.png"
