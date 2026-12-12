#!/bin/bash
# tools/test-iii.sh [seconds-until-pause] -- the plugin beside coop3.asi in one headless 1.0 game (the co-op repo's runner):
# the plugin opens the pause menu after N s (P100_SHOW=N), our page opens 5 s later; screenshots of the Xvfb display to
# build/test/pause.png and build/test/page.png; with P100_SUB=N (and P100_FAKE=1: a few vehicles marked in) vehicle list N's
# page 3 s later, build/test/sub.png
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-/data/Projects/gta3-coop-asi}
disp=${P100_DISPLAY:-:91}
wait=${1:-40}
mkdir -p "$here/build/test"
cd "$coop"
ASI_EXTRA="$here/build/gta3-100.asi" core/tools/asi-run.sh -t $((wait + 150)) -n p100 -d $disp COOP_AUTOSTART=1 COOP_FORCE=1 COOP_SKIPINTRO=1 P100_SHOW=$wait ${P100_SUB:+P100_SUB=$P100_SUB} ${P100_FAKE:+P100_FAKE=$P100_FAKE} &
run=$!
sleep 5
for i in $(seq $((wait + 100))); do log=$(find "$coop/gameasi/run/p100" -name gta3-100.log 2>/dev/null | head -1); grep -qs "menu page in" "$log" && break; sleep 1; done
sleep 0.5
DISPLAY=$disp import -window root "$here/build/test/pause.png"
sleep 6
DISPLAY=$disp import -window root "$here/build/test/page.png"
if [ -n "$P100_SUB" ]; then sleep 5; DISPLAY=$disp import -window root "$here/build/test/sub.png"; fi
kill $run 2>/dev/null || true; wait $run 2>/dev/null || true
find "$coop/gameasi/run/p100" -name 'gta3-100.log' -exec cp {} "$here/build/test/" \; -quit
echo "$here/build/test/pause.png $here/build/test/page.png"
