#!/bin/bash
# tools/test-vc.sh [seconds-until-pause] -- the plugin alone, no other mod, in one headless Vice City 1.0 game (the co-op repo's
# runner, our plugin in the place of its own: P100_ALONE starts the game):
# the plugin opens the pause menu after N s and our page 5 s after it shows (P100_SHOW=N); screenshots of the Xvfb display to
# build/test/vc-pause.png and build/test/vc-page.png; P100_SUB=N also opens import list N (vc-sub.png), P100_FAKE=1 marks cars in
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-/data/Projects/gtavc-coop-asi}
disp=${P100_DISPLAY:-:93}
wait=${1:-40}
mkdir -p "$here/build/test"
cd "$coop"
ASI_PLUGIN="$here/build/gtavc-100.asi" core/tools/asi-run.sh -t $((wait + 400)) -n p100vc -d $disp P100_ALONE=1 P100_SHOW=$wait ${P100_SUB:+P100_SUB=$P100_SUB} ${P100_FAKE:+P100_FAKE=$P100_FAKE} &
run=$!
sleep 5
logdir=$coop/gameasivc/run/p100vc
for i in $(seq $((wait + 300))); do log=$(find "$logdir" -name coopvc.log 2>/dev/null | head -1); grep -qs "menu page in" "$log" && break; sleep 1; done
DISPLAY=$disp xdotool mousemove 1279 719	# the menu cursor out of the shot (it rests in the middle of the screen)
sleep 1
DISPLAY=$disp import -window root "$here/build/test/vc-pause.png"
sleep 6
DISPLAY=$disp import -window root "$here/build/test/vc-page.png"
if [ -n "$P100_SUB" ]; then sleep 5; DISPLAY=$disp import -window root "$here/build/test/vc-sub.png"; fi
kill $run 2>/dev/null || true; wait $run 2>/dev/null || true
cp "$log" "$here/build/test/gtavc-100.log"
echo "$here/build/test/vc-pause.png $here/build/test/vc-page.png"
