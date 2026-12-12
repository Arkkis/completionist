#!/bin/bash
# tools/test-iii.sh [seconds-until-pause] -- the plugin beside coop3.asi in one headless 1.0 game (the co-op repo's runner):
# Escape opens the pause menu after N s, our page opens 5 s later (P100_SHOW=1); screenshots of the Xvfb display to
# build/test/pause.png and build/test/page.png
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-/data/Projects/gta3-coop-asi}
disp=${P100_DISPLAY:-:91}
wait=${1:-40}
mkdir -p "$here/build/test"
cd "$coop"
ASI_EXTRA="$here/build/gta3-100.asi" core/tools/asi-run.sh -t $((wait + 150)) -n p100 -d $disp COOP_AUTOSTART=1 P100_SHOW=1 &
run=$!
sleep $wait
log=$(find "$coop/gameasi/run/p100" -name gta3-100.log | head -1)
for i in $(seq 30); do	# Escape until the pause menu shows (it does not open during the intro cutscene)
	DISPLAY=$disp xdotool mousemove 300 200 click 1 key Escape; sleep 1
	grep -q "menu page in" "$log" && break
	DISPLAY=$disp xdotool key Escape; sleep 3
done
sleep 0.5
DISPLAY=$disp import -window root "$here/build/test/pause.png"
sleep 6
DISPLAY=$disp import -window root "$here/build/test/page.png"
wait $run || true
find "$coop/gameasi/run/p100" -name 'gta3-100.log' -exec cp {} "$here/build/test/" \; -quit
echo "$here/build/test/pause.png $here/build/test/page.png"
