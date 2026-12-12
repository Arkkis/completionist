#!/bin/bash
# tools/pair-iii.sh [seconds] -- the plugin beside coop3.asi in a linked host and guest (the co-op repo's asi-pair.sh, slot 3:
# displays :103 host, :104 guest): the host marks a few vehicles in (P100_FAKE=1), the guest's plugin opens its pause menu after
# N s, our page 5 s later (P100_SHOW=N) and vehicle list P100_SUB (default 0) 3 s after that; screenshots
# build/test/guest-pause.png, guest-page.png, guest-sub.png, logs build/test/{host,join}-completionist-iii.log
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
coop=${COOP_REPO:-$here/../gta3-coop-asi}
TESTHOOKS=1 "$here/tools/build.sh" >/dev/null
wait=${1:-60}
sub=${P100_SUB:-0}
mkdir -p "$here/build/test"
cd "$coop"
ASI_EXTRA="$here/build/testhooks/completionist-iii.asi" core/tools/asi-pair.sh -s 3 -t $((wait + 150)) -h "P100_FAKE=1" -g "P100_SHOW=$wait P100_SUB=$sub" COOP_AUTOSTART=1 >/dev/null 2>&1 &
run=$!
sleep 5
logdir=$coop/gameasi/run/join3
for i in $(seq $((wait + 100))); do log=$(find "$logdir" -name completionist-iii.log 2>/dev/null | head -1); grep -qs "menu page in" "$log" && break; sleep 1; done
sleep 0.5
DISPLAY=:104 import -window root "$here/build/test/guest-pause.png"
sleep 6
DISPLAY=:104 import -window root "$here/build/test/guest-page.png"
sleep 5
DISPLAY=:104 import -window root "$here/build/test/guest-sub.png"
kill $run 2>/dev/null || true; wait $run 2>/dev/null || true
cp "$log" "$here/build/test/join-completionist-iii.log"
cp "$(find "$coop/gameasi/run/host3" -name completionist-iii.log | head -1)" "$here/build/test/host-completionist-iii.log"
grep -a "menu\|CRASH\|linked" "$logdir/coop-asi.log" | head -5
