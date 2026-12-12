# GTA 100% Progress ASI

An ASI plugin that shows what is left for 100% completion, for:

- GTA III (1.0 exe): done
- GTA Vice City: to do
- GTA San Andreas: to do

It runs on the original game executables through an ASI loader (Ultimate ASI Loader), works in plain singleplayer,
and runs beside the co-op ASI mod (`gta3-coop-asi`) and other mods.

## GTA III

The pause menu gets a **100% CHECKLIST** row under STATS. Its page shows the percentage, then every 100% item with its
count (story missions, the eight RC and off-road one-offs, hidden packages, stunt jumps, rampages, paramedic, lives
saved, taxi fares, firefighter and vigilante per island, both import-export garages, the emergency vehicle crane), in
two columns: unfinished rows first, finished ones green after them. It shows progress only and changes nothing.

![pause menu](docs/iii-pause.png)
![the page on a co-op guest](docs/iii-guest.png)

Install: copy `gta3-100.asi` into the game folder (beside `gta3.exe`, with the ASI loader as `dinput8.dll`). The plugin
logs to `gta3-100.log`.

How it goes in beside other mods: it chains the one call of the menu's draw, answers its two text keys at the menu's
own `CText::Get` calls, and inserts its row into the pause menu when that first opens, after the co-op plugin's CO-OP row
is in (every page a moved row leads to gets its BACK row moved with it). The page is the exe's unused page 22 (the PS2's
save-failed page). With eight rows the pause menu's row spacing goes from 24 to 20 so QUIT clears the title bar. A menu
table or call site another mod changed is left alone and logged.

Co-op: the guest runs no mission script, so its own counts mean nothing. The plugin is a co-op extra
(`include/coop_plugin.h`, copied from `gta-coop-core`: feature bit 16, block tag 128): the host sends its counts twice
a second and a guest that has them shows the host's checklist, titled "THE HOST'S GAME". Both players need the plugin; without
co-op, or with it on one side only, each side shows its own game.

## Build and test

- `tools/build.sh` builds `build/gta3-100.asi` (clang-cl, MSVC headers and libraries in `/opt/msvc`, or `MSVC=`).
- `tools/test-iii.sh [seconds]` runs it beside `coop3.asi` in one headless 1.0 game with the co-op repo's runner
  (`COOP_REPO`, default `/data/Projects/gta3-coop-asi`): after the wait, Escape (xdotool) until the pause menu shows, our
  page 5 s later (`P100_SHOW=1`); screenshots `build/test/pause.png` and `page.png`.
- `tools/pair-iii.sh [seconds]` does the same on a linked guest beside `coop3.asi` (`guest-pause.png`, `guest-page.png`).
