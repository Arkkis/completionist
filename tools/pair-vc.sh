#!/bin/bash
# tools/pair-vc.sh [seconds] -- the plugin beside coopvc.asi in a linked host and guest (the co-op repo's asi-pair.sh, slot 3:
# displays :103 host, :104 guest): the guest's plugin opens its pause menu after N s, our page 5 s later (P100_SHOW=N);
# screenshots build/test/vc-guest-pause.png, vc-guest-page.png, logs build/test/{host,join}-gtavc-100.log
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-/data/Projects/gtavc-coop-asi}
wait=${1:-60}
mkdir -p "$here/build/test"
cd "$coop"
ASI_EXTRA="$here/build/gtavc-100.asi" core/tools/asi-pair.sh -s 3 -t $((wait + 120)) -g "P100_SHOW=$wait" COOP_AUTOSTART=1 COOP_SKIPINTRO=1 COOP_DROPMISSION=intro >/dev/null 2>&1 &
run=$!
sleep 5
logdir=$coop/gameasivc/run/join3
for i in $(seq $((wait + 100))); do log=$(find "$logdir" -name gtavc-100.log 2>/dev/null | head -1); grep -qs "menu page in" "$log" && break; sleep 1; done
sleep 1
DISPLAY=:104 import -window root "$here/build/test/vc-guest-pause.png"
sleep 6
DISPLAY=:104 import -window root "$here/build/test/vc-guest-page.png"
kill $run 2>/dev/null || true; wait $run 2>/dev/null || true
cp "$log" "$here/build/test/join-gtavc-100.log"
cp "$(find "$coop/gameasivc/run/host3" -name gtavc-100.log | head -1)" "$here/build/test/host-gtavc-100.log"
grep -a "menu\|CRASH\|linked" "$coop/gameasivc/run/join3/coop-asi.log" | head -5
