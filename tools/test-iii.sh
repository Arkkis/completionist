#!/bin/bash
# tools/test-iii.sh [seconds-until-pause] -- the plugin alone, no other mod, in one headless 1.0 game (the co-op repo's runner, our plugin in
# the place of its own: P100_ALONE starts the game):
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
ASI_PLUGIN="$here/build/gta3-100.asi" core/tools/asi-run.sh -t $((wait + 400)) -n p100 -d $disp P100_ALONE=1 P100_SHOW=$wait ${P100_SUB:+P100_SUB=$P100_SUB} ${P100_FAKE:+P100_FAKE=$P100_FAKE} &
run=$!
sleep 5
for i in $(seq $((wait + 300))); do log=$(find "$coop/gameasi/run/p100" -name coop3.log 2>/dev/null | head -1); grep -qs "menu page in" "$log" && break; sleep 1; done
DISPLAY=$disp xdotool mousemove 1279 719	# the menu cursor out of the shot (it rests in the middle of the screen)
sleep 0.5
DISPLAY=$disp import -window root "$here/build/test/pause.png"
sleep 6
DISPLAY=$disp import -window root "$here/build/test/page.png"
if [ -n "$P100_SUB" ]; then sleep 5; DISPLAY=$disp import -window root "$here/build/test/sub.png"; fi
kill $run 2>/dev/null || true; wait $run 2>/dev/null || true
find "$coop/gameasi/run/p100" -name 'coop3.log' -exec cp {} "$here/build/test/gta3-100.log" \; -quit
echo "$here/build/test/pause.png $here/build/test/page.png"
