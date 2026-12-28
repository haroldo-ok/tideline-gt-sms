# Tideline GT (Sega Master System)

An original branching-route coastal racer. Its name, car, courses, artwork and tunes were made for this
project; nothing is taken from another game.

**Controls:** left/right steer, 1 accelerate, 2 brake, PAUSE pauses.
Tap brake while steering at speed to drift. Pass traffic closely for a speed boost.
Steer left or right of the sign at each fork to pick the next course. 7 courses, 8 routes, 2 endings.

**Modes:** Grand Tour (4 courses), Rival Duel (the same, against Marlow) and Time Attack (one course, no traffic,
best time saved per course). Easy, Normal and Hard change the clock, the traffic and Marlow's pace. Hard adds a
quarter to the final score and Easy takes a quarter off. While paused, button 2 quits to the title.

**Cars:** Tern (balanced), Skua (fast, heavy) and Plover (quick, grippy). Close calls and drifts within four
seconds of each other chain into a score multiplier; a bump breaks the chain.

**4 MB extras:** three car models, trucks and buses, a rendered route map, two ending scenes and an eighth course,
Copper Orchards, in Time Attack. The 1 MB version recolours one car, adds motorbikes and has a text route map.

**Hardware:** 50 Hz consoles are detected and the game, clock and music are paced to match 60 Hz. If a YM2413 FM
unit is found, the FM arrangements play and the PSG handles the engine and effects.

**Menus:** button 1 on the title opens the race menu, then the music menu (4 tunes or engine only, with preview); button 2 shows
the Best Tideliners table. Top-eight scores ask for initials and are kept in battery-backed cartridge RAM.
The starter names in the table are made up.

## How it works
- `tools/world.c` builds each course from 3D polygons and renders every camera step.
- `tools/cars.c` models the vehicles and title scene in 3D and renders the sprites.
- `tools/enc.cpp` turns the frames into tile and name-table updates that fit the console's bandwidth.
- `src/video.s` plays that stream; the car's position picks the frame, so driving controls the picture.
- `src/main.c` is the game. `tools/music.py` holds the tunes.

**Camera height on screen:** `HORIZ` in `tools/world.c` sets the horizon line. A larger number moves the road, the
car and the traffic down together. Rebuild the data afterwards.

## Build
Needs gcc, g++, python3 + numpy, SDCC 4.2+ and devkitSMS in `~/.devkitsms`.
`sh data.sh` renders and encodes everything, then `sh build.sh` makes `TidelineGT.sms`.
Tests: `smstest TidelineGT.sms tests/route0.txt` (run after a build).

## Music
`tools/music.py` holds the arrangements as chords, melody, bass and drum patterns. It compiles them to one
stream per sound channel, with repeated bars stored once. The engine borrows the chord channel only when
pulling away, changing gear, braking or off the road.

## 1 MB version
`LITE=1 sh data.sh && LITE=1 sh build.sh` makes `TidelineGT_1MB.sms`. The road picture moves in 4.4 m steps
(about 15 fps) instead of 2.2 m, scenery is simpler, and courses are 66% as long with their own timer and
starter scores. Run `data.sh` again without `LITE` before rebuilding the 4 MB version, as both share `gen/`.
Its tests are `menu_1mb`, `controller_1mb`, `modes`, `duel`, `tour_1mb`, `drift` and `route0` to `route7`.

## Tested on real hardware
| Version | Console | Result | Reported by |
|---|---|---|---|
| 1 MB | Master System, on a Sony Trinitron CRT | Runs. The screen border was magenta; now fixed to black | ormedream, itch.io, December 2026 |
| 1 MB | Game Gear | Runs | ormedream, itch.io, December 2026 |

The border fix itself has been checked in the test emulator, not yet on a console.

## Not verified on hardware
The 4 MB version, FM units, 50 Hz pacing, and whether saves survive a power-off. Other emulators are untested too.
The main ROM is 4 MB, so it needs an emulator or flash cartridge that supports that size.

## Test emulator
`testemu/` is the devkitSMS skill's headless emulator with two additions: `SMSTEST_PAL=1` runs 313 lines at 50 Hz,
and `SMSTEST_FM=file` emulates the FM port, logs its writes and counts any that come too fast. The `expectborder 0` test command
fails if the area around the picture is ever anything but black.
