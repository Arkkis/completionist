#!/bin/bash
# tools/pair-iii.sh [seconds] -- the plugin beside coop3.asi in a linked host and guest (the co-op repo's asi-pair.sh, slot 3:
# displays :103 host, :104 guest): the guest's pause menu is opened by Escape, our page 5 s later (P100_SHOW=1);
# screenshots build/test/guest-pause.png, guest-page.png, logs build/test/{host,join}-gta3-100.log
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-/data/Projects/gta3-coop-asi}
wait=${1:-60}
mkdir -p "$here/build/test"
cd "$coop"
ASI_EXTRA="$here/build/gta3-100.asi" core/tools/asi-pair.sh -s 3 -t $((wait + 150)) COOP_AUTOSTART=1 P100_SHOW=1 >/dev/null 2>&1 &
run=$!
sleep $wait
log=$(find "$coop/gameasi/run/join3" -name gta3-100.log | head -1)
for i in $(seq 30); do
	DISPLAY=:104 xdotool mousemove 300 200 click 1 key Escape; sleep 1
	grep -q "menu page in" "$log" && break
	DISPLAY=:104 xdotool key Escape; sleep 3
done
sleep 0.5
DISPLAY=:104 import -window root "$here/build/test/guest-pause.png"
sleep 6
DISPLAY=:104 import -window root "$here/build/test/guest-page.png"
kill $run 2>/dev/null || true; wait $run 2>/dev/null || true
cp "$log" "$here/build/test/join-gta3-100.log"
cp "$(find "$coop/gameasi/run/host3" -name gta3-100.log | head -1)" "$here/build/test/host-gta3-100.log"
grep -a "menu\|CRASH\|linked" "$coop/gameasi/run/join3/coop-asi.log" | head -5
