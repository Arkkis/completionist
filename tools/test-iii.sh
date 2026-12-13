#!/bin/bash
# tools/test-iii.sh [seconds-until-pause] -- the plugin alone, no other mod, in one headless 1.0 game (the co-op repo's runner, our plugin in
# the place of its own: P100_ALONE starts the game):
# the plugin opens the pause menu after N s (P100_SHOW=N), our page opens 5 s later; screenshots of the Xvfb display to
# build/test/pause.png and build/test/page.png; with P100_SUB=N (and P100_FAKE=1: a few vehicles marked in) vehicle list N's
# page 3 s later, build/test/sub.png; with P100_FIND=1 the finders' page (find.png) and the stunt jump finder turned off (find2.png);
# with P100_TP=1 and no pause (wait 0) the player beside a hidden package, its radar circle (radar.png); with P100_DODO=1 and no
# pause the Dodo flights and a flare run bought: the run's shop spot (dodo-shop.png), the plane coming (dodo-plane.png), its flare
# falling and burning (dodo-flare.png, dodo-flare2.png)
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-$here/../gta3-coop-asi}
TESTHOOKS=1 "$here/tools/build.sh" >/dev/null
disp=${P100_DISPLAY:-:91}
wait=${1:-40}
mkdir -p "$here/build/test"
cd "$coop"
ASI_PLUGIN="$here/build/testhooks/completionist-iii.asi" core/tools/asi-run.sh -t $((wait + 400)) -n p100 -d $disp P100_ALONE=1 $([ "$wait" != 0 ] && echo P100_SHOW=$wait) ${P100_SUB:+P100_SUB=$P100_SUB} ${P100_FAKE:+P100_FAKE=$P100_FAKE} ${P100_FIND:+P100_FIND=1} ${P100_TP:+P100_TP=1} ${P100_DODO:+P100_DODO=1} &
run=$!
sleep 5
logf() { find "$coop/gameasi/run/p100" \( -name coop3.log -o -name "completionist-iii.log" \) 2>/dev/null | head -1; }
until_log() { for i in $(seq 300); do grep -qs "$1" "$(logf)" && return 0; sleep 1; done; return 1; }
if [ "$wait" = 0 ] && [ -n "$P100_DODO" ]; then
	until_log "beside the flare run's spot" && sleep 1.5 && DISPLAY=$disp import -window root "$here/build/test/dodo-shop.png"
	until_log "the plane coming" && sleep 3.5 && DISPLAY=$disp import -window root "$here/build/test/dodo-plane.png"
	until_log "by the flare" && sleep 2 && DISPLAY=$disp import -window root "$here/build/test/dodo-flare.png"
	sleep 6; DISPLAY=$disp import -window root "$here/build/test/dodo-flare2.png"
	until_log "dodo: done" || true
	pkill -P $run 2>/dev/null; kill $run 2>/dev/null || true; wait $run 2>/dev/null || true	# its Xvfb and the game too: a killed run left them
	cp "$(logf)" "$here/build/test/completionist-iii.log"
	exit 0
fi
if [ "$wait" = 0 ]; then
	for i in $(seq 300); do log=$(find "$coop/gameasi/run/p100" \( -name coop3.log -o -name "completionist-iii.log" \) 2>/dev/null | head -1); grep -qs "player put beside" "$log" && break; sleep 1; done
	sleep 2; DISPLAY=$disp import -window root "$here/build/test/radar.png"
	pkill -P $run 2>/dev/null; kill $run 2>/dev/null || true; wait $run 2>/dev/null || true	# its Xvfb and the game too: a killed run left them
	find "$coop/gameasi/run/p100" \( -name coop3.log -o -name "completionist-iii.log" \) -exec cp {} "$here/build/test/completionist-iii.log" \; -quit
	exit 0
fi
for i in $(seq $((wait + 300))); do log=$(find "$coop/gameasi/run/p100" \( -name coop3.log -o -name "completionist-iii.log" \) 2>/dev/null | head -1); grep -qs "menu page in" "$log" && break; sleep 1; done
DISPLAY=$disp xdotool mousemove 1279 719	# the menu cursor out of the shot (it rests in the middle of the screen)
sleep 0.5
DISPLAY=$disp import -window root "$here/build/test/pause.png"
sleep 6
DISPLAY=$disp import -window root "$here/build/test/page.png"
if [ -n "$P100_SUB" ]; then sleep 5; DISPLAY=$disp import -window root "$here/build/test/sub.png"; fi
if [ -n "$P100_FIND" ]; then sleep 2.5; DISPLAY=$disp import -window root "$here/build/test/find.png"; sleep 3; DISPLAY=$disp import -window root "$here/build/test/find2.png"; fi
pkill -P $run 2>/dev/null; kill $run 2>/dev/null || true; wait $run 2>/dev/null || true	# its Xvfb and the game too: a killed run left them
find "$coop/gameasi/run/p100" \( -name coop3.log -o -name "completionist-iii.log" \) -exec cp {} "$here/build/test/completionist-iii.log" \; -quit
echo "$here/build/test/pause.png $here/build/test/page.png"
