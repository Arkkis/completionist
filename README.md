# GTA 100% Progress ASI

An ASI plugin that shows what is left for 100% completion, for:

- GTA III (1.0 exe): done
- GTA Vice City: to do
- GTA San Andreas: to do

It runs on the original game executables through an ASI loader (Ultimate ASI Loader), works in plain singleplayer,
and runs beside the co-op ASI mod (`gta3-coop-asi`) and other mods: it chains the one call it hooks.

The feature was first written inside the re3-based co-op build (`re3-dl`) as a pause-menu page; this is its standalone
ASI version, drawn over the game instead (the co-op plugin already uses the menu's free pages).

## GTA III

Press **F7** in game to show or hide the checklist: the percentage, then every 100% item with its count
(story missions, the eight RC and off-road one-offs, hidden packages, stunt jumps, rampages, paramedic, lives saved,
taxi fares, firefighter and vigilante per island, both import-export garages, the emergency vehicle crane).
Unfinished rows come first, finished ones green at the bottom.

Install: copy `gta3-100.asi` into the game folder (beside `gta3.exe`, with the ASI loader as `dinput8.dll`).
Change the key in `gta3-100.ini` beside it:

```ini
[checklist]
key=F7
```

(`F1`..`F12`, a letter or digit, or a virtual-key code like `0x77`.) The plugin logs to `gta3-100.log`.

Co-op: the guest runs no mission script, so its own counts mean nothing. The plugin is a co-op extra
(`include/coop_plugin.h`, copied from `gta-coop-core`: feature bit 16, block tag 128): the host sends its counts twice
a second and a guest that has them shows the host's checklist, titled "(HOST)". Both players need the plugin; without
co-op, or with it on one side only, each side shows its own game.

## Build and test

- `tools/build.sh` builds `build/gta3-100.asi` (clang-cl, MSVC headers and libraries in `/opt/msvc`, or `MSVC=`).
- `tools/test-iii.sh [seconds]` runs it beside `coop3.asi` in one headless 1.0 game with the co-op repo's runner
  (`COOP_REPO`, default `/data/Projects/gta3-coop-asi`), shown from the start (`P100_SHOW=1`), and saves a screenshot
  to `build/test/shot.png`.
