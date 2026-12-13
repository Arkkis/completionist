#!/bin/bash
# tools/test-vc.sh [seconds-until-pause] -- the plugin alone, no other mod, in one headless Vice City 1.0 game (the co-op repo's
# runner, our plugin in the place of its own: P100_ALONE starts the game):
# the plugin opens the pause menu after N s and our page 5 s after it shows (P100_SHOW=N); screenshots of the Xvfb display to
# build/test/vc-pause.png and build/test/vc-page.png; P100_SUB=N also opens import list N (vc-sub.png), P100_FAKE=1 marks cars in;
# P100_FIND=1 the finders' page (vc-find.png) and the stunt jump finder turned off (vc-find2.png); P100_TP=1 and no pause (wait 0)
# the player beside a hidden package, its radar circle (vc-radar.png); P100_DODO=1 and no pause the Dodo flights and a flare run
# bought: the run's shop spot (vc-dodo-shop.png), the plane coming (vc-dodo-plane.png), its flare falling and burning (vc-dodo-flare.png, vc-dodo-flare2.png)
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-$here/../gtavc-coop-asi}
TESTHOOKS=1 "$here/tools/build.sh" >/dev/null
disp=${P100_DISPLAY:-:93}
wait=${1:-40}
mkdir -p "$here/build/test"
cd "$coop"
ASI_PLUGIN="$here/build/testhooks/completionist-vc.asi" core/tools/asi-run.sh -t $((wait + 400)) -n p100vc -d $disp P100_ALONE=1 $([ "$wait" != 0 ] && echo P100_SHOW=$wait) ${P100_SUB:+P100_SUB=$P100_SUB} ${P100_FAKE:+P100_FAKE=$P100_FAKE} ${P100_FIND:+P100_FIND=1} ${P100_TP:+P100_TP=150} ${P100_DODO:+P100_DODO=1} &
run=$!
sleep 5
logdir=$coop/gameasivc/run/p100vc
findlog() { find "$logdir" \( -name coopvc.log -o -name completionist-vc.log \) 2>/dev/null | head -1; }
until_log() { for i in $(seq 500); do grep -qs "$1" "$(findlog)" && return 0; sleep 1; done; return 1; }
if [ "$wait" = 0 ] && [ -n "$P100_DODO" ]; then
	until_log "beside the flare run's spot" && sleep 6 && DISPLAY=$disp import -window root "$here/build/test/vc-dodo-shop.png"
	until_log "the plane coming" && sleep 3.5 && DISPLAY=$disp import -window root "$here/build/test/vc-dodo-plane.png"
	until_log "by the flare" && sleep 2 && DISPLAY=$disp import -window root "$here/build/test/vc-dodo-flare.png"
	sleep 6; DISPLAY=$disp import -window root "$here/build/test/vc-dodo-flare2.png"
	until_log "dodo: done" || true
	cp "$(findlog)" "$here/build/test/completionist-vc.log"
	pkill -P $run 2>/dev/null; kill $run 2>/dev/null || true; wait $run 2>/dev/null || true	# its Xvfb and the game too: a killed run left them
	exit 0
fi
if [ "$wait" = 0 ]; then
	for i in $(seq 400); do log=$(findlog); grep -qs "player put beside" "$log" && break; sleep 1; done
	sleep 2; for k in 1 2 3; do DISPLAY=$disp import -window root "$here/build/test/vc-radar$k.png"; sleep 4; done; cp "$here/build/test/vc-radar1.png" "$here/build/test/vc-radar.png"
	cp "$log" "$here/build/test/completionist-vc.log"
	pkill -P $run 2>/dev/null; kill $run 2>/dev/null || true; wait $run 2>/dev/null || true	# its Xvfb and the game too: a killed run left them
	exit 0
fi
for i in $(seq $((wait + 300))); do log=$(findlog); grep -qs "menu page in" "$log" && break; sleep 1; done
DISPLAY=$disp xdotool mousemove 1279 719	# the menu cursor out of the shot (it rests in the middle of the screen)
sleep 1
DISPLAY=$disp import -window root "$here/build/test/vc-pause.png"
sleep 6
DISPLAY=$disp import -window root "$here/build/test/vc-page.png"
if [ -n "$P100_SUB" ]; then sleep 5; DISPLAY=$disp import -window root "$here/build/test/vc-sub.png"; fi
if [ -n "$P100_FIND" ]; then sleep 2.5; DISPLAY=$disp import -window root "$here/build/test/vc-find.png"; sleep 3; DISPLAY=$disp import -window root "$here/build/test/vc-find2.png"; fi
cp "$log" "$here/build/test/completionist-vc.log"
pkill -P $run 2>/dev/null; kill $run 2>/dev/null || true; wait $run 2>/dev/null || true	# its Xvfb and the game too: a killed run left them
echo "$here/build/test/vc-pause.png $here/build/test/vc-page.png"
