# Completionist

An ASI plugin that shows what is left for 100% completion, for:

- GTA III (1.0 exe): done
- GTA Vice City (1.0 exe): done
- GTA San Andreas (1.0 US exe): done

It runs on the original game executables through an ASI loader (Ultimate ASI Loader), works in plain singleplayer,
and runs beside the co-op ASI mods (`gta3-coop-asi`, `gtavc-coop-asi`, `gtasa-coop-asi`) and other mods.

Download: the [releases](../../releases) page has a zip per game (the plugin, this README and the changelog). Put the
`.asi` beside the game's exe or in its `scripts` folder, with an ASI loader such as Ultimate ASI Loader.

## GTA III

The pause menu gets a **100% CHECKLIST** row under STATS. Its page shows the percentage, then every 100% item with its
count (story missions, the eight RC and off-road one-offs, hidden packages, stunt jumps, rampages, paramedic, lives
saved, taxi fares, firefighter and vigilante per island, both import-export garages, the emergency vehicle crane), in
two columns: unfinished rows first, finished ones green after them. It shows progress only and changes nothing.

Each vehicle list (Portland and Shoreside import-export, the emergency vehicle crane) is a row of the page that opens
its own page: every vehicle the list wants, green DONE once delivered.

![pause menu](docs/iii-pause.png)
![the page on a co-op guest](docs/iii-guest.png)
![a vehicle list](docs/iii-vehicles.png)

Install: copy `completionist-iii.asi` into the game folder (beside `gta3.exe`, with the ASI loader as `dinput8.dll`). The plugin
logs to `completionist-iii.log`.

How it goes in beside other mods: it chains the one call of the menu's draw, answers its two text keys at the menu's
own `CText::Get` calls, and inserts its row into the pause menu when that first opens, after the co-op plugin's CO-OP row
is in (every page a moved row leads to gets its BACK row moved with it). The page is the exe's unused page 22 (the PS2's
save-failed page), the vehicle lists page 23. With eight rows the pause menu's row spacing goes from 24 to 20 so QUIT clears the title bar. A menu
table or call site another mod changed is left alone and logged.

Co-op: the guest runs no mission script, so its own counts mean nothing. The plugin is a co-op extra
(`include/coop_plugin.h`, copied from `gta-coop-core`: feature bit 16, block tag 128): the host sends its counts twice
a second (with which vehicles each list has) and a guest that has them shows the host's checklist, titled "THE HOST'S GAME". Both players need the plugin; without
co-op, or with it on one side only, each side shows its own game.

## GTA Vice City

The same page in the Vice City pause menu: a **100% CHECKLIST** row under STATS, beside the co-op plugin's CO-OP row.
Its rows follow Vice City's 100%: story missions, the one-offs with their district (Hotring, Bloodring, Dirtring, the
rifle range, Trial by Dirt, the test track, PCJ Playground, Cone Crazy, the three RC jobs, the five chopper checkpoints,
Distribution, Checkpoint Charlie), hidden packages, stunt jumps, rampages, stores robbed, Sunshine Autos races and
imports, properties, paramedic, firefighter and vigilante level 12, taxi fares and Pizza Boy.

Sunshine Autos' four import lists are rows of the page, each opening a page with its six cars, green DONE once
delivered.

![pause menu](docs/vc-pause.png)
![the page on a co-op guest](docs/vc-guest.png)
![an import list](docs/vc-vehicles.png)

Install: copy `completionist-vc.asi` into the game folder (beside `gta-vc.exe`, with the ASI loader). Log `completionist-vc.log`.
The page is the exe's unused page 24, the vehicle lists page 23 (both PS2 save pages); the co-op extra is the same as in III (the guest shows "THE HOST'S GAME"; while
linked the co-op plugin keeps the world running behind the menu, so the game shows through).

## GTA San Andreas

The same page in the San Andreas pause menu: a **100% CHECKLIST** row under STATS, beside the co-op plugin's CO-OP row.
It holds the 187 points the game's own percentage is made of: story missions, gang tags, snapshots, horseshoes, oysters,
the shooting range, the three gyms, trucking, the quarry, the boat and bike schools, taxi fares, paramedic, firefighter
and vigilante level 12, the freight train, pimping, the stadium events, the three couriers and the bike challenges, valet
parking. A one-off shows where it is until done.

Three rows open lists of their own: the 30 imports for the docks (the three boards), the 27 races and the 32 houses to
buy, each green DONE once in.

![pause menu](docs/sa-pause.png)
![the page on a co-op guest](docs/sa-guest.png)
![the imports](docs/sa-vehicles.png)

Install: copy `completionist-sa.asi` into the game folder or its `scripts` folder (beside `gta-sa.exe`, with the ASI loader).
Log `completionist-sa.log`. Any other exe than 1.0 US is left alone, and the log says so. The pages are 30 and 31 of the
exe's menu table; the co-op extra is the same as in III (the guest shows "THE HOST'S GAME").

**Radar finders**: the **RADAR FINDERS** row's page switches five of them: gang tags (green), snapshots (yellow),
horseshoes (orange), oysters (blue) and unique stunt jumps (pink). They work as described below for III and Vice City.

**Dodo flare runs**, as below: both shop spots are on Grove Street, a run costs $50,000, and the flare lands on the
nearest of the finders' things still to do.

![a radar circle, San Andreas](docs/sa-radar.png)

## Radar finders (III and Vice City)

The checklist page has a **RADAR FINDERS** row. Its page toggles four rows: three finders (hidden packages, unique
stunt jumps and rampages) and the Dodo flare runs. Near one not yet done, a circle on the radar shows the 40 m area it is in (blue a package, pink a
stunt jump, orange a rampage); the item itself is somewhere inside, not at the centre (the centre is moved by a hash
of the item's position). All four rows are on at every start; the switches are not saved. A co-op guest's stunt jump finder uses
the host's jumps (sent in the co-op block); packages and rampages are the guest's mirrored world.

**Dodo flare runs** (from re3-dl's co-op extras). Standing in a shop spot and pressing TAB buys the Dodo flights once per
save ($1,000,000); the spot beside it then sells flare runs the same way ($25,000 in III, $50,000 in Vice City). A plane (the Dodo in III, the Skimmer in
Vice City) flies over the buyer and drops a burning flare on the nearest hidden package, stunt jump or rampage still to
do; the flare burns, with a red mark on the radar, until that thing is done. The spots show a corona and their price;
in III one is beside each safehouse (Portland, Staunton, Shoreside), in Vice City by the Ocean View Hotel. Bought
flights and burning flares are kept per save in a file beside it (`<save>.completionist`), so they stay bought when the
row is turned off and on, or the game restarted. Off hides the spots, the plane and the flares. In co-op the host's
flights, flares and plane show on the guest (co-op feature 16, block tag 128); the guest's avatar buys with the host's
money (by walking into the spot: the host cannot read the guest's keys).

![finders page](docs/iii-finders.png)
![a radar circle](docs/iii-radar.png)
![finders page, Vice City](docs/vc-finders.png)
![a radar circle, Vice City](docs/vc-radar.png)

## Build and test

- `tools/build.sh` builds `build/completionist-iii.asi`, `-vc.asi` and `-sa.asi` (clang-cl, MSVC headers and libraries in `/opt/msvc`, or `MSVC=`).
  The `P100_*` switches below exist only in a test build (`TESTHOOKS=1 tools/build.sh`, into `build/testhooks/`), which the test scripts make themselves.
- Releases: `.github/workflows/build.yml` builds all three on every push; a push to main releases v`VERSION` when `CHANGELOG.md` has its
  heading and nothing under Unreleased, else a dev prerelease (`tools/package.sh` makes the zips).
- `tools/test-iii.sh [seconds]` runs it alone, no other mod loaded, in one headless 1.0 game with the co-op repo's runner
  (`COOP_REPO`, default `../gta3-coop-asi`): with `P100_ALONE=1` (test only) the plugin skips the movies and
  starts a new game itself; the pause menu opens after the wait, our page 5 s later (`P100_SHOW=N`); screenshots
  `build/test/pause.png` and `page.png`. The single-player screenshots above come from it.
- `tools/pair-iii.sh [seconds]` does the same on a linked guest beside `coop3.asi` (`guest-pause.png`, `guest-page.png`).
- `tools/test-vc.sh [seconds]` (alone) and `tools/pair-vc.sh [seconds]` (beside `coopvc.asi`): the same for Vice City
  (`COOP_REPO`, default `../gtavc-coop-asi`; the opening cutscene holds the pause menu: wait 200 s); screenshots `vc-pause.png`,
  `vc-page.png`, `vc-guest-pause.png`, `vc-guest-page.png`.
- `tools/test-sa.sh [seconds]` (alone) and `tools/pair-sa.sh [seconds]` (beside `coopsa.asi`): the same for San Andreas
  (`COOP_REPO`, default `../gtasa-coop-asi`); the pair script also has the host buy a flare run, `P100_SAVE=1` then saves and
  loads the game, `P100_TP=60` shoots a finder's radar circle instead (screenshots `sa-*.png`).
- Vehicle lists: `P100_FAKE=1` marks a few vehicles delivered, `P100_SUB=N` opens list N from the page (`sub.png`,
  `vc-sub.png`); the pair scripts do both (`guest-sub.png`, `vc-guest-sub.png`).
- Finders: `P100_FIND=1` opens the finders page and turns the stunt jump finder off (`find.png`, `find2.png`,
  `vc-find.png`, `vc-find2.png`); `P100_TP=1` with a wait of 0 puts the player beside a hidden package and shoots the
  radar (`radar.png`, `vc-radar.png`); `P100_DODO=1` with a wait of 0 gives money, buys the flights and a flare run and
  shoots the shop, the plane coming and the flare (`dodo-shop.png`, `dodo-plane.png`, `dodo-flare.png`, `dodo-flare2.png`,
  `vc-dodo-*.png`).

## Community

Discord (a channel for each of the mods): https://discord.gg/hBREqxz3Sc

## License

MIT (`LICENSE`). Not affiliated with Rockstar Games; no game code or data is included: the plugin reads and patches the
running game.
