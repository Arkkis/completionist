#!/bin/bash
# tools/pair-sa.sh [seconds] -- the plugin beside coopsa.asi in a linked host and guest (the co-op repo's asi-pair.sh, slot 3):
# the guest's plugin opens its pause menu after N s, our page 5 s later, then list 0 (P100_SHOW=N P100_SUB=0); the host marks a few
# rows in (P100_FAKE), then buys the Dodo flights and a flare run on Grove Street (P100_DODO); P100_TP=N: the host beside a horseshoe
# instead, N s in, its radar circle. Pictures build/test/sa-guest-{pause,page,sub}.png, sa-dodo-{shop,plane,flare,flare2}.png,
# sa-radar.png; P100_SAVE=1: after the flare run the host saves in slot 8 and loads it (sa-loaded.png); logs build/test/{host,join}-completionist-sa.log
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-$here/../gtasa-coop-asi}
TESTHOOKS=1 "$here/tools/build.sh" >/dev/null || exit 1
wait=${1:-90}
mkdir -p "$here/build/test"
cd "$coop"
runs=$coop/gameasisa/run
find "$runs/host3" "$runs/join3" -name completionist-sa.log -delete 2>/dev/null
rm -f "$runs/host3/wine.log" "$runs/join3/wine.log"
ASI_EXTRA="$here/build/testhooks/completionist-sa.asi" core/tools/asi-pair.sh -s 3 -t 400 -h "P100_FAKE=1 ${P100_TP:+P100_TP=$P100_TP}$([ -n "$P100_TP" ] || echo "P100_DODO=$([ -n "$P100_SAVE" ] && echo 2 || echo 1)")" -g "P100_SHOW=$wait P100_SUB=0" COOP_AUTOSTART=1 COOP_SKIPINTRO=1 COOP_DROPMISSION=intro > "$here/build/test/pair-sa.txt" 2>&1 &
run=$!
findlog() { find "$runs/$1" -name completionist-sa.log 2>/dev/null | head -1; }
on() { disp=$(sed -n 's/.*gamescope display \(:[0-9]*\).*/\1/p' "$runs/$1/wine.log" 2>/dev/null | head -1); disp=${disp:-$2}; }
# (gamescope's root window holds no picture: the game's own window, the one that shows something)
shot() {
	local w best=0 v t="$here/build/test/.$1.png"
	for w in $(DISPLAY=$disp xdotool search --name '' 2>/dev/null) root; do
		DISPLAY=$disp import -silent -window "$w" "$t" 2>/dev/null || continue
		v=$(identify -format '%w %[fx:int(standard_deviation*1e6)]' "$t" | awk '{ print ($1 >= 640) ? $2 + 1 : 0 }')
		if [ "$v" -gt "$best" ]; then best=$v; mv "$t" "$here/build/test/$1.png"; fi
	done
	rm -f "$t"; [ "$best" -gt 0 ] || echo "no picture: $1"
}
until_log() { for i in $(seq 300); do grep -qs "$2" "$(findlog $1)" && return 0; kill -0 $run 2>/dev/null || break; sleep 0.5; done; echo "not seen in the $1 log: $2"; return 1; }
guest() {
	until_log join3 "menu page in" || return; on join3 :104; sleep 1; shot sa-guest-pause
	until_log join3 "our page opened" && sleep 1 && shot sa-guest-page
	until_log join3 "test: list" && sleep 1 && shot sa-guest-sub
}
host() {
	if [ -n "$P100_TP" ]; then until_log host3 "player put beside" && on host3 :103 && sleep 3 && shot sa-radar; return; fi
	until_log host3 "beside the flare run's spot" || return; on host3 :103; sleep 6; shot sa-dodo-shop
	until_log host3 "the plane coming" && sleep 3 && shot sa-dodo-plane
	until_log host3 "by the flare" && sleep 2 && shot sa-dodo-flare
	sleep 6; shot sa-dodo-flare2; until_log host3 "dodo: done"
	[ -z "$P100_SAVE" ] || { until_log host3 "from beside the save"; sleep 10; shot sa-loaded; }
}
guest & g=$!
host & h=$!
wait $g $h
cp "$(findlog join3)" "$here/build/test/join-completionist-sa.log"
cp "$(findlog host3)" "$here/build/test/host-completionist-sa.log"
for w in host3 join3; do WINEPREFIX="$coop/gameasisa/wine-$w" wineserver -k 2>/dev/null; done	# both games of this pair
kill $run 2>/dev/null; wait $run 2>/dev/null
true
