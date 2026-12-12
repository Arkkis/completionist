#!/bin/bash
# tools/pair-vc.sh [seconds] -- the plugin beside coopvc.asi in a linked host and guest (the co-op repo's asi-pair.sh, slot 3:
# displays :103 host, :104 guest): the guest's plugin opens its pause menu after N s, our page 5 s later (P100_SHOW=N);
# the host marks a few cars in (P100_FAKE), the guest opens import list 1;
# screenshots build/test/vc-guest-pause.png, vc-guest-page.png, vc-guest-sub.png, logs build/test/{host,join}-completionist-vc.log
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-$here/../gtavc-coop-asi}
TESTHOOKS=1 "$here/tools/build.sh" >/dev/null
wait=${1:-60}
mkdir -p "$here/build/test"
cd "$coop"
ASI_EXTRA="$here/build/testhooks/completionist-vc.asi" core/tools/asi-pair.sh -s 3 -t $((wait + 120)) -h "P100_FAKE=1" -g "P100_SHOW=$wait P100_SUB=0" COOP_AUTOSTART=1 COOP_SKIPINTRO=1 COOP_DROPMISSION=intro >/dev/null 2>&1 &
run=$!
sleep 5
logdir=$coop/gameasivc/run/join3
for i in $(seq $((wait + 100))); do log=$(find "$logdir" -name completionist-vc.log 2>/dev/null | head -1); grep -qs "menu page in" "$log" && break; sleep 1; done
sleep 1
DISPLAY=:104 import -window root "$here/build/test/vc-guest-pause.png"
sleep 6
DISPLAY=:104 import -window root "$here/build/test/vc-guest-page.png"
sleep 5
DISPLAY=:104 import -window root "$here/build/test/vc-guest-sub.png"
kill $run 2>/dev/null || true; wait $run 2>/dev/null || true
cp "$log" "$here/build/test/join-completionist-vc.log"
cp "$(find "$coop/gameasivc/run/host3" -name completionist-vc.log | head -1)" "$here/build/test/host-completionist-vc.log"
grep -a "menu\|CRASH\|linked" "$coop/gameasivc/run/join3/coop-asi.log" | head -5
