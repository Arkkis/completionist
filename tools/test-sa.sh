#!/bin/bash
# tools/test-sa.sh [seconds-until-pause] -- the plugin alone, no other mod, in one hidden San Andreas 1.0 US game (the co-op repo's
# runner, our plugin in the place of its own: P100_ALONE starts the game):
# the plugin opens the pause menu N s into the game and our page 5 s after it shows (P100_SHOW=N); screenshots to
# build/test/sa-pause.png and build/test/sa-page.png; P100_SUB=N also opens list N (sa-sub.png), P100_FAKE=1 marks some rows in;
# P100_FIND=1 the finders' page (sa-find.png) and the stunt jump finder toggled (sa-find2.png)
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-$here/../gtasa-coop-asi}
TESTHOOKS=1 "$here/tools/build.sh" >/dev/null
wait=${1:-20}
mkdir -p "$here/build/test"
cd "$coop"
logdir=$coop/gameasisa/run/p100sa
rm -f "$logdir/wine.log"
find "$logdir" \( -name coopsa.log -o -name completionist-sa.log \) -delete 2>/dev/null || true
ASI_PLUGIN="$here/build/testhooks/completionist-sa.asi" core/tools/asi-run.sh -t $((wait + 400)) -n p100sa -d ${P100_DISPLAY:-:93} P100_ALONE=1 P100_SHOW=$wait ${P100_SUB:+P100_SUB=$P100_SUB} ${P100_FAKE:+P100_FAKE=$P100_FAKE} ${P100_FIND:+P100_FIND=1} &
run=$!
findlog() { find "$logdir" \( -name coopsa.log -o -name completionist-sa.log \) 2>/dev/null | head -1; }
# (gamescope's root window holds no picture: the game's own window, the one that shows something)
shot() {
	local w best=0 v t="$here/build/test/.shot.png"
	for w in $(DISPLAY=$disp xdotool search --name '' 2>/dev/null) root; do
		DISPLAY=$disp import -silent -window "$w" "$t" 2>/dev/null || continue
		v=$(identify -format '%w %[fx:int(standard_deviation*1e6)]' "$t" | awk '{ print ($1 >= 640) ? $2 + 1 : 0 }')
		if [ "$v" -gt "$best" ]; then best=$v; mv "$t" "$here/build/test/$1.png"; fi
	done
	rm -f "$t"; [ "$best" -gt 0 ] || echo "no picture: $1"
}
until_log() { for i in $(seq $((wait + 300))); do grep -qs "$1" "$(findlog)" && return 0; kill -0 $run 2>/dev/null || break; sleep 1; done; echo "not seen in the log: $1"; return 1; }
until_log "menu page in" 
# the runner draws in gamescope where it can, on a display of its own
disp=$(sed -n 's/.*gamescope display \(:[0-9]*\).*/\1/p' "$logdir/wine.log" 2>/dev/null | head -1); disp=${disp:-${P100_DISPLAY:-:93}}
sleep 1; shot sa-pause
if until_log "our page opened"; then
	sleep 1; shot sa-page
	if [ -n "$P100_SUB" ]; then until_log "test: list" && sleep 1 && shot sa-sub; fi
	if [ -n "$P100_FIND" ]; then until_log "test: list" && sleep 1 && shot sa-find; sleep 4; shot sa-find2; fi
fi
cp "$(findlog)" "$here/build/test/completionist-sa.log" || true
WINEPREFIX="$coop/gameasisa/wine-p100sa" wineserver -k 2>/dev/null; wait $run 2>/dev/null
echo "$here/build/test/sa-pause.png $here/build/test/sa-page.png"
