# Spaceshipment (session 11)

A port of the real, previously-unmodified, officially shipped Playdate game
**Spaceshipment** (released Nov 2024) - a gravity-based lunar-lander-style
delivery puzzle across 50 levels. Pilot a ship using thrust/rotation
through space, navigate around planets that exert real gravitational pull,
and land on a target to complete each level. ~3,000 lines across ~30 files
in `src/`, 50 real level files, 2 real bundled fonts, ~55 real bundled
images (planet-mass-tier animation tables, background starfield/flyby
sprites, HUD art), and 4 real bundled sound effects.

No native (non-Playdate) Vircon32 sibling port of this game exists anywhere
in this environment (checked first, per this project's own established
practice) - unlike most of the recent ports in this catalog, there was no
prior-art shortcut to lean on for level-data conversion or asset layout;
the level-embedding format, planet-texture repacking scheme, and rock-mask
pre-baking pipeline below are all original design work for this port.

## Performance: a real, dominant per-frame cost found and fixed (session 11, follow-up)

**User report**: the game "is running super slowly" during real gameplay.
Profiled via the WebEmulator's F6 CPU/GPU perf overlay (reading its
`cpu-text`/`gpu-text` DOM content directly through Puppeteer, not just
eyeballing screenshot colors) against REAL gameplay states (Aiming and
Flying), not a static screen - `scripts/profile_spaceshipment.js` (new).
Baseline: CPU pegged at a flat **100%** in both Aiming and Flying, and
already **61%** on the mostly-idle title screen; GPU stayed under 10%
throughout, confirming the cost was in CPU-side work issuing/preparing
draw calls, not GPU rasterization time itself.

**Two leads were checked directly by temporarily stubbing each call out and
re-measuring** (not guessed at): `drawTarget()`'s 6 per-frame ellipse-arc
calls turned out to be a minor contributor (re-enabling it alone barely
moved the needle, ~1-2 percentage points) - **not** the dominant cost
despite being the more obvious-looking suspect (ellipse arcs are a known
O(radius)-ish cost elsewhere in this shim). `trail.c`'s flight-trail system
was the real dominant cost by a wide margin: disabling `drawTarget()` +
`drawTrajectory()` + the whole trail system together dropped Aiming from
100% to ~58%; re-enabling *just* the trail system alone (target and
trajectory still off) shot it straight back to 100% - isolating it as the
actual bottleneck, confirming a lead the user's own initial investigation
had already flagged as worth checking.

**Root cause**: `drawTrail()`'s `gfx->drawBitmap()` of the 400x240 masked
pixel-buffer trail canvas (see the trail bug entry below) triggers
`shim/pd_impl_bitmap.h`'s `pd_impl_gfx_drawPixelBufferBitmap()` - a real
per-pixel CPU-side run-length scan across the bitmap's full 400x240 = 96,000
cells, **every single frame**, regardless of how much of the canvas is
actually mask-visible. This is a genuine, general O(width*height) shim
cost with no way to skip mostly-transparent regions faster - confirmed by
the "even Aiming state, which never adds a single trail point, still
pegged the CPU at 100% with only the trail system re-enabled" finding
above (a fresh, empty trail canvas costs exactly the same 96,000-cell scan
as a full one).

**Fix**: `trail.c` no longer uses a full-screen bitmap+mask at all. The
trail is now a bounded point-list ring buffer (`TRAIL_MAX_POINTS`=2048,
oldest points quietly age out once full) drawn directly to the screen each
frame as individual real `fillRect()` calls (each hitting this shim's own
O(1) solid-color fast path) - cost is now proportional to how much trail
actually exists (near-zero for a fresh level) instead of a fixed 96,000-cell
tax paid every frame regardless of content. `addNextTrailPosition()` (the
continuous per-physics-tick trail marker during flight) is additionally
decimated to every 3rd tick - real profiling showed even the new
proportional-cost design still ramping CPU load from ~73% to ~99% over
just 5 seconds of sustained flight as points accumulated; decimating gives
roughly 3x the flight duration before reaching the same accumulated point
count, the same "reduce total work while keeping the same honest visual
shape" tradeoff `games/pdxlander` already used for its own terrain density.

**Measured result** (same F6 overlay, same real gameplay states, before vs.
after all fixes in this section): title screen 61% -> unaffected (not
gameplay-critical, left as-is); Aiming 100% -> ~81-95% (no longer pegged
at the hard cap); Flying 100% (immediately, and staying there) -> starts
around 70-76% and ramps only to ~79-88% after 5 continuous seconds (was
reaching 99-100% in that same window before the fix) - a real, substantial,
directly-measured improvement in exactly the states the user reported as
slow, not just a synthetic/idle-screen number.

**Also fixed regardless of its performance impact (a real correctness
bug, found while reading `pd_impl_drawLine`'s thick-line path during this
investigation)**: `drawTrajectory()`'s preview line was drawn via
`gfx->drawLine(..., 2, (LCDColor)&grey50[0])` - `grey50` a real
`LCDPattern` array, not a solid color. This shim's `drawLine()` width>1
path (a single rotozoomed-rectangle GPU draw call) had **zero
pattern-color handling** - the pattern's raw pointer VALUE was silently
reinterpreted as if it were a solid `LCDColor` integer, rendering as
whatever undefined tint that happened to resolve to, not the intended
dithered grey. Per direct instruction, fixed the simple way at the GAME
level (not by extending the shim's own pattern-rendering support further)
- the trajectory line now draws as plain solid white, which reads clearly
against this game's black starfield background where the original grey
dither would have been faint anyway. Matches this project's own
established precedent for this exact class of fix (see `games/worm`'s own
"cave walls" pattern -> solid-color simplification, CLAUDE.md) - a simple
game-side color-constant swap instead of building out fuller
pattern-rendering support in the shim for a case where the game's own
visual intent doesn't strictly require the exact original dithered look.

## Status: real end-to-end gameplay verified, one known remaining cosmetic gap

Title screen -> level-select screen (starfield background, flyby sprites,
lock icons, level-name/attempt-count text) -> real interactive gameplay
(aiming with direction/power modes, a live gravity-predicted trajectory
line, launch, real physics-driven flight past a rotating-texture planet,
the ship's own trail) - all confirmed working via the WebEmulator+Puppeteer
workflow. Two real, serious bugs were found and fixed along the way (a
crash on entering the very first level, and a "huge white box hides the
entire level" visual bug) - see below for both. One smaller cosmetic issue
remains not fully root-caused (see "Known remaining issue").

## Scope decisions

### Level data: baked into the ROM at build time (no filesystem)

Real Playdate reads each level's `.obl` file (`Source/levels/*.obl`, a
simple text format - whitespace-separated numbers in a fixed per-level-type
order, `#` starts a comment) from the game's own read-only bundle at
runtime via `pd->file->open()`/`read()`. This shim has no filesystem for
bundled read-only assets at all (CLAUDE.md point 3) - every level is baked
into the ROM instead via `tools/gen_levels.py`, using this dialect's
`embedded int[N] = "path";` directive (VIRCON32_C_DIALECT.md section 3/16.4,
the same technique `games/sokoban`/`games/blockdude` established for their
own level data). See that script's own header comment for the exact fixed
per-level RECORD LAYOUT chosen (a padded fixed-size block per level -
`LEVEL_MAX_PLANETS`=59, `LEVEL_MAX_WALLS`=336, the real maximums found by
scanning every one of the 50 real files - ~305KB total embedded data,
trivial for ROM). `tools/gen_levels.py` also REPLICATES
`level_select/levels.c`'s own original cumulative-offset algorithm
(including its "landed on the exact same spot as the previous node"
`+150,+50` collision nudge) in Python at build time, since that positioning
logic originally ran against `pd->file->listfiles()` results at runtime -
the level-select screen's node layout is now just a direct read of
precomputed positions.

All 50 real levels are kept - none dropped for convenience, matching this
project's own established "cut only what's genuinely impossible, not for
convenience" standard (see e.g. `games/sokoban`'s README for the same
reasoning applied to its own 18 level packs).

### `.rok`/`.png` level backgrounds: pre-flattened at build time

19 of the 50 levels ship a `.rok` sidecar (a tiny polygon list - a "rock
mask") that real hardware rasterizes AT RUNTIME
(`level/level_loader.c`'s `trySetRockBackground()`) via
`pushContext(mask)` + `fillPolygon()` for each rock shape, then composites
`images/background/rocks.png` through that mask onto a background that's
either solid black (hides the starfield) or fully transparent (lets stars
show through), depending on a leading flag in the `.rok` file. That
composition cannot run on this shim: `pushContext`'s software target only
supports `clear`/`setPixel`/`fillRect`/`drawRect`/`fillTriangle`/
`fillEllipse` for real - `fillPolygon` while pushed is a documented SAFE
NO-OP (drawing a runtime rock mask this way would silently produce an
all-black or all-transparent "mask", not a missing shape - a real
correctness hazard, not just a missing visual).

Since the whole composition is fully deterministic (fixed polygon vertices,
fixed source image, fixed hideStars flag), `tools/gen_rock_backgrounds.py`
does the IDENTICAL composition ONCE at build time with PIL instead,
producing one final flattened 400x240 background PNG per `.rok` level -
baked and registered exactly like the other 4 levels that ship a plain
`.png` sidecar background (no runtime masking system needed at all; both
kinds are registered under the same `"levels/bg/<index>"` key shape, and
`loadBitmap()` naturally returns NULL for the 27 levels with no background
at all, matching upstream's own `backgroundImage` staying NULL).

### Planet mass-tier textures: real, general Vircon32 hardware constraint requiring a genuine downscale

Spaceshipment ships 8 planet "mass tier" animation tables
(`Source/images/planets/*-table-W-H.png`, each a 10-column x 5-row grid of
50 rotation-animation frames, one tier per planet mass value
180/300/400/600/900/1200/1800/4800) - a level's actual planet mass looks up
the nearest tier and (for masses that don't exactly match a tier, which is
the overwhelming majority - only 3 of ~250 total planet instances across
all 50 levels use an EXACT tier mass) scales the texture to the real
radius via `drawScaledBitmap`.

Four of the eight tables already fit under Vircon32's 1024x1024 max GPU
texture dimension at full native resolution (180/300/400/600 - the
largest, `600-table-100-100.png`, is 1000x500). The other four badly
exceed it - **`900` is 1500x750, `1200` is 2000x1000, `1800` is 3000x1500,
and `4800` is 8000x4000 (32 million total pixels, ~30x the ~1M pixel
budget of one 1024x1024 texture)**. A grid RESHAPE alone (the technique
`games/retrotime`'s `repack_spritesheets.py` established for tall/thin
tables whose total pixel AREA already fits some squarer shape) cannot fix
these - the total pixel area itself is too large at ANY grid shape for the
three biggest, matching the same conclusion `games/retrotime` reached for
3 of its own sprite sheets, and requiring a genuine RESOLUTION downscale,
not just reflowing.

`tools/repack_planets.py`'s exact packing math: laying out 50 frames as a
squarer **8-column x 7-row** grid (56 slots, 6 unused) instead of the
source's native 10x5 gives a LARGER safe per-cell cap than a naive 10-wide
layout would - `max cell = min(1024/8, 1024/7) = min(128, 146) = 128px`,
notably better than the ~102px a 10-column layout would force. Applied
uniformly as `bakedCell = min(nativeCell, 128)`:

| Mass tier | Native cell | Baked cell | Baked table size |
|---|---|---|---|
| 180 | 30px | 30px (untouched) | 240x210 |
| 300 | 50px | 50px (untouched) | 400x350 |
| 400 | 67px | 67px (untouched) | 536x469 |
| 600 | 100px | 100px (untouched) | 800x700 |
| 900 | 150px | 128px | 1024x896 |
| 1200 | 200px | 128px | 1024x896 |
| 1800 | 300px | 128px | 1024x896 |
| 4800 | 800px | 128px | 1024x896 |

The four already-small tiers are completely untouched at full native
resolution; the four oversized tiers all get the same real 128px cell -
a mild ~15% reduction for 900, up to the unavoidable ~6.25x linear
downscale for 4800 (the "Supergiant" tier, used in exactly one level,
`19-Supergiant.obl`) given the hardware's fixed 1024x1024 ceiling. A
per-tier multi-texture split (baking 4800 across 2+ textures for extra
resolution) was considered and NOT pursued - added build/runtime
complexity not justified for one level's fidelity, matching this project's
own standing bias toward the simpler uniform design once a real hardware
constraint forces SOME quality loss regardless.

Because the baked cell size no longer always matches upstream's own
implied "native pixel size = the correct on-screen size" assumption for
the 4 downscaled tiers, `src/level/draw_planets.c` does **not** replicate
upstream's split "exact texture match draws unscaled / no match scales to
nearest bucket" logic verbatim - it uses `drawScaledBitmap` UNCONDITIONALLY
for every planet, computing `scale = (real physics radius) / (bakedCell/2)`
against whichever baked cell size was actually used for that planet's
nearest mass tier. This keeps on-screen planet SIZE always exactly correct
(driven by the same physics-derived radius as upstream, unaffected by
which resolution was baked) - only texture DETAIL is reduced for the 4
downscaled tiers, confirmed visually correct in the gameplay screenshots
below (the mid-size planet in the verification level renders with a clean,
correctly-sized rotating texture).

### PDSynth replaced with a real SamplePlayer-based engine-sound module

Spaceshipment uses `pd->sound->synth` for two things: a continuously
speed/position-modulated "rocket engine" hum (`level.c`'s
`playRocketSound()`, driven every physics tick from the player's live
velocity/screen position) and a two-pitch UI "selection change" blip
(`level_select.c`). `playdate_synth` is placeholder-only on this shim by
the project's original scope decision (no DSP hardware to synthesize
arbitrary waveforms at runtime - the same class of limitation as runtime
bitmap/sound creation) - an EMPTY struct with no function-pointer fields at
all, so using it is a compile error, the safest possible failure mode for
a feature this hardware genuinely cannot back.

`src/utils/enginesound.h`/`.c` (new, not part of upstream) replaces both
real call sites with the REAL SamplePlayer `setRate()`/`setVolume()`/
`play(repeat)` API this shim already implements for real, driven by two
build-time-synthesized WAV assets (`tools/gen_engine_sounds.py`): a short,
EXACTLY-periodic white-noise loop (`rocket.wav` - the same random block
repeated back-to-back so the loop point is a genuinely identical
sample-to-sample transition, avoiding an audible click) whose playback
RATE is modulated each tick to approximate the "faster/rougher as the ship
speeds up" feedback a player actually notices, and a short two-harmonic
decaying tone (`blip.wav`) at a fixed reference pitch, with the UI's two
real pitches (60/80) reached via `setRate(targetHz / 440)`. This is a
faithful reproduction of "sound reacts continuously to live gameplay
state" - just built on pitch-shifted sample playback (a real Vircon32
hardware capability, VIRCON32_C_DIALECT.md section 17.6) instead of a true
synth engine, following the same "bake the deterministic parts, approximate
the rest" precedent `games/stellarator`'s `gen_sounds.py` established for
an unrelated game's own runtime-synthesized sound effects.

**Follow-up, session 11: the rocket engine hum was removed entirely, by
direct user preference, not a bug fix.** The approximation above genuinely
worked as designed - it played, looped, varied pitch/volume with speed,
and (once a separate real bug where it briefly un-stopped itself on
crash/landing was fixed - see "Performance"/CLAUDE.md for that one) started
and stopped at the right moments. Shown the real result running in the
actual game, the user's own judgment was that a pitch-shifted noise-sample
loop just doesn't sound good as a replacement for the original's real
synthesized engine noise ("i want that audio removed as it sounds really
bad") - a direct preference call once the actual sound was heard, not a
correctness problem with the port. The same class of finding as
`games/pdxlander`'s own thin-line-dashing tradeoff (CLAUDE.md) - shown the
real tradeoff running, not just described, the user's actual preference
differed from what preserving fidelity alone would have kept.
`updateEngineSound()` (`src/utils/enginesound.c`) is now a real no-op
rather than deleted outright - `setupEngineSound()`/`stopEngineSound()`/
`playRocketSound()` (`level.c`) all still compile and call through
cleanly, `g_rocketPlaying` simply never becomes `true` so
`stopEngineSound()`'s own guard makes it a no-op automatically, and no
other call site needed to change. `playSelectionBlip()` and every other
real sound in the game (crash/win/click/launch, all baked WAVs) are
untouched - this was specifically about the continuous engine hum, not
the whole audio system.

### Unicode button-icon glyphs baked as a spare ASCII codepoint

Upstream draws "Ⓐ" (U+24B6, the game's own stylised "press the A button"
icon) and "£" (a decorative icon glyph baked into the pixel font, not a
real currency symbol - used once, the level-select "£ Play" hint) via
`kUTF8Encoding`. This dialect's source charset is CP1252
(VIRCON32_C_DIALECT.md section 12), so neither character can be written as
a literal in source at all. Both of this game's real bundled fonts
(`full-circle`/`full-circle-2x`) turned out to ALREADY have their special
icon glyph as the 96th cell, immediately following the 95 standard
printable-ASCII glyphs in the same contiguous row-major order their
`.fnt` metrics files list - meaning no font reordering tool was needed at
all (unlike `games/puzzleland`'s `reorder_font.py`, needed there because
that game's fonts listed glyphs in a genuinely non-alphabetical custom
order): both fonts just get registered as 96-char fonts (`firstChar=32,
numChars=96`), treating ASCII codepoint 127 (DEL, otherwise unused and
never given real DEL semantics here) as the 96th slot. Every call site that
used to draw the literal "Ⓐ"/"£" now builds a small `int[]` "string"
containing `127` directly instead, with `kASCIIEncoding` (there's nothing
multi-byte to decode any more). See `src/utils/rensutils.h`'s
`ICON_A_STR`/`ICON_POUND_STR`.

### Save data: real memcard-backed named files (not the .obl asset path)

`pd->file` is used for exactly 3 things upstream, all genuine SAVE DATA
(not bundled read-only assets) - `save` (highest completed level + a
per-level attempt counter), `last_played`, and `hide_hud` (a HUD-visibility
toggle set from the system menu). This shim's real multi-file named
on-card storage (`shim/pd_impl_file.h`, up to `PD_FILE_MAX_NAMED_FILES`=8
files) is exactly what real save data on this platform is FOR - all three
are kept as genuine `pd->file` reads/writes, unmodified in spirit from
upstream, just with `sys->formatString`'s `"%d\n"`/`"%s%d "` calls replaced
by manual `itoa()`+`strcat()` (no varargs on this dialect) building/parsing
the identical simple text format.

### Assets baked vs. deliberately excluded

All real, game-rendered assets are baked: both bundled fonts
(`full-circle`/`full-circle-2x`), every background/hint/planet image (~55
individual textures after the planet-table repacking above), all 4 real
bundled sound effects (`ui_click.wav`/`launch.wav`/`level_complete.wav`/
`explode.wav`, baked unmodified - `wav2vircon` accepted their differing
source formats, mono/stereo and 44100/48000Hz, directly with no
reprocessing needed), and all 50 levels/backgrounds. `Source/images/
launcher/*` (the Playdate system launcher icon, card art, and
splash/launch images shown by the OS's own app-picker UI before the game's
own code ever runs) is the one directory NOT baked - it's not an asset the
GAME itself ever draws, matching the same real-Playdate-SDK convention
every other port in this catalog already treats as out of scope (only
`pdxinfo`-referenced OS chrome, never touched by `pd_api` draw calls).

### Crank input: real, working, no workaround needed

The crank is load-bearing gameplay input throughout this game -
`level/level.c`'s `processAimInput()` uses `sys->getCrankChange()` to steer
aim direction and adjust launch power, `level_select/level_select.c`'s
`changeSelectedWithCrank()` uses it to scroll between levels, and
`level_loader.c` reads `sys->getCrankAngle()` once per level load to seed
the initial aim direction. All of this Just Works on this shim's real
simulated crank (L/R shoulder buttons, `shim/pd_impl_sys_extra.h`, first
proven working in `games/formula1`'s lane-change-by-crank mechanic) with
zero call-site changes needed - confirmed by reading the shim source
before assuming any workaround would be needed, per this project's own
established practice.

## Dialect conversion notes

Beyond the by-now-standard list already documented for many prior ports in
this catalog (no `enum`, no ternary, no comma operator in a `for` loop's
increment clause, no `static` at all - function-local OR file-scope, no
`f`/`F` float-literal suffixes, `Type[N] name` array declaration order,
`Type* name` not `Type name[]` for array-decaying PARAMETERS, `struct` is
definition-only - no `typedef struct {...} Name;`/no `struct X` at use
sites, POINTER multi-declarators fail but plain ones work, mandatory
`&function` for callbacks via the typedef'd-signature idiom, `const char*`
-> `int*`, `sinf`/`cosf`/`atan2f`/`sqrtf`/`roundf`/`powf`/`fabsf` ->
`sin`/`cos`/`atan2`/`sqrt`/`round`/`pow`/`fabs`, no `cbrtf` at all -
`pow(x, 1.0/3.0)`, no `log10` - `log(x)/log(10.0)`) - see each source
file's own header comment for the fully itemized per-file conversion list.
Two things new to this project:

- **Every nested subdirectory needs its OWN `pd_api.h` redirect copy, not
  just `src/`'s.** This game's own directory structure (`src/level/`,
  `src/level_select/`, `src/utils/`, `src/end_credits/`) is deeper than
  most prior single-level `src/` ports in this catalog - `games/playpong`
  already established that nested quoted `#include "pd_api.h"` resolves
  relative to the INCLUDING file's own directory, so each subdirectory
  needed its own one-line forwarding copy at the correct relative depth
  (`../../../../include/pd_api.h`, one more `../` than `src/pd_api.h`
  itself). The same rule applies to EVERY cross-directory `#include` in
  this game's own source, not just the `pd_api.h` redirect - a same-file
  header living in a DIFFERENT subdirectory than the file including it
  needs an explicit relative path (`"../utils/rensutils.h"`, not bare
  `"rensutils.h"`), caught project-wide via a small one-shot Python fixer
  (`tools/fix_includes.py`) rather than by hand per file, given the volume
  of cross-directory includes across ~20 files.
- **`gfx->getTextWidth(NULL, ...)` does NOT fall back to the currently-set
  font like real Playdate hardware documents.** Real Playdate's NULL font
  argument means "use whatever font is currently active" (upstream relies
  on this directly - `level_select/draw.c`'s `drawTextBox()` calls
  `gfx->setFont(getFullCircle2xFont())` in the caller, then
  `getTextWidth(NULL, ...)` in the callee, expecting it to measure against
  that just-set font). This shim's `getTextWidth` doesn't implement that
  fallback at all - `shim/pd_impl_text.h`: `isCustom = (font != NULL &&
  font->isCustom)` - a NULL font silently falls back to the BIOS font's
  fixed, much narrower glyph width instead. This produced a REAL, visually
  confusing bug (see below) and was fixed by passing the real font
  explicitly at this one call site rather than relying on the
  NULL-means-current-font contract this shim doesn't implement.

## Real bugs found and fixed

### 1. Crash on entering the very first level: `free()` on a garbage, never-initialized pointer

**Symptom**: selecting level 1 from the level-select screen crashed the
native emulator outright - `ERROR: INVALID MEMORY WRITE`, `Instruction
Pointer = 0x20001D41`.

**Root-caused** via `-g program` debug symbols (VIRCON32_C_DIALECT.md
section 17.4's technique) mapping the IP directly into `misc.h`'s own
`free()` - specifically inside `merge_free_malloc_blocks`, meaning `free()`
had been handed a pointer that passed its own `if(!ptr) return;` guard
(i.e. a value the guard considered "not null") but wasn't a real
allocation. Bisected by temporarily disabling every `free()` call site in
this game's own source one at a time (found via `grep -n "call
__function_free$"` against the assembled `.asm`, cross-referenced against
`compile.exe -g`'s own C-source line mapping) until the crash disappeared -
`level/toasts.c`'s `toastImage`.

Upstream declares `static LCDBitmap *toastImage;` with **no initializer**,
relying on real C's guarantee that statics/globals are zero-initialized.
This dialect does not reliably provide that guarantee (`games/pdxlander`'s
own README documents the identical lesson for a different game/different
field) - `toastImage` held genuine GARBAGE at program start, and
`checkForToasts()`'s first-ever call (which happens exactly on entering
level 1, the first level with a tutorial toast message) called
`gfx->freeBitmap(toastImage)` on that garbage pointer. The shim's own
`freeBitmap()` DOES guard with `bitmap == NULL` (a real equality check,
safe regardless of what NULL's actual bit pattern is) - but that only
catches the case where the pointer is genuinely NULL; a garbage non-NULL
value sails straight through and crashes when dereferenced/freed.

**Fixed** with an explicit `LCDBitmap* toastImage = NULL;` initializer -
the same fix class as `games/pdxlander`'s own uninitialized-global lesson,
found here in a completely different game/field, reinforcing that lesson
as a real, recurring platform trap worth checking for proactively on any
future port (grep every global pointer declaration for a missing
initializer, not just the ones a crash happens to point at).

A related, smaller finding along the way: `level/level.c`'s own
`LevelData g_levelData` (holding the `planets`/`walls` malloc'd arrays)
originally used the same "explicitly set to `NULL` before the first
`free()`+`malloc()` cycle" pattern - reasonable in general (matches the
pdxlander lesson), but investigated directly here too since it's the same
shape of code: this dialect's own documented `NULL == -1, not 0`
convention (VIRCON32_C_DIALECT.md section 12 - "memory address 0 is valid
on Vircon32, so the null pointer is -1") means `misc.h`'s own `free()`
implementation's `if(!ptr) return;` guard - which assumes NULL is the same
as literal integer 0 - would NOT actually catch a genuinely-NULL(-1)
pointer either, if it were ever exercised. Since this specific field
turned out NOT to be the cause of the reported crash (confirmed by
bisection), it was left as pre-allocated real small blocks
(`malloc(sizeof(Planet))`/`malloc(sizeof(Wall))`) instead of NULL, sidestepping
the question of what this platform's `free(NULL)` really does rather than
leaving it as an untested assumption.

### 2. "A huge white box hides the entire level" - a real, general `newBitmap(..., kColorClear)` gap

**Symptom**: after fixing the crash above, every level rendered with a
large, solid white rectangle covering roughly the top-left two-thirds of
the screen, completely hiding the mothership/planets/target/HUD
underneath.

**Root-caused by bisection** (disabling `drawLevel()`'s own pieces one at a
time - trajectory prediction, launch-sequence HUD, the toast system itself
- until the box disappeared): `level/trail.c`'s `resetTrail()`, which
creates the ship's flight-trail canvas via
`gfx->newBitmap(400, 240, kColorClear)`, relying on real Playdate's
per-pixel ALPHA channel to make undrawn trail-canvas pixels genuinely
transparent when the finished trail is `drawBitmap()`'d over the screen
every frame.

This shim's plain pixel-buffer `LCDBitmap` is strictly 1 bit per pixel
(black or white) with **no alpha channel at all** unless a SEPARATE mask
bitmap is explicitly attached via `setBitmapMask()`.
`shim/pd_impl_bitmap.h`'s `newBitmap()` only special-cases
`kColorBlack`/`kColorXOR` for its initial fill - `kColorClear` (and
anything else) silently falls back to solid WHITE. `drawBitmap()` then
draws that as one big OPAQUE 400x240 white rectangle over the entire
screen every single frame - looking exactly like "a giant white box covers
the level", nothing about the visual symptom obviously pointed at "the
trail system" as the cause, which is why this needed real bisection rather
than code inspection to find.

**Fixed** by giving the trail canvas a REAL mask - the one genuine
per-pixel transparency mechanism this shim has. The mask starts fully
black (all bits 0 = fully transparent, matching the intended "nothing
drawn yet" state) and every trail-plotting call marks the SAME pixels
visible in the mask as it draws into the image, via one shared
`trailPlot()` helper, so the two buffers can't drift out of sync. This also
required replacing `plotTrailX()`/`plotTrailRestart()`'s `drawLine()`/
`drawEllipse()` calls with simple Bresenham-stepped `trailPlot()` point
sequences - both `drawLine`/`drawEllipse` are a documented SAFE NO-OP
while a context is pushed (`shim/pd_impl_context.h`), so they would never
have drawn anything at all regardless of the mask fix; `fillRect` (what
`trailPlot()` uses) is one of the operations pushContext genuinely
supports for real.

This is a general, previously-undiscovered shim-level gap (not specific to
this game) worth flagging for any future port that creates a
`kColorClear`-backed bitmap expecting real transparency without attaching
an explicit mask.

**Follow-up, session 11 (performance investigation)**: this same mask-based
fix turned out to have traded the crash for a real, separate PERFORMANCE
bug - drawing the full 400x240 masked bitmap every frame is itself a
96,000-cell CPU-side cost regardless of content. See "Performance" above
for the full story - the trail system was ultimately redesigned again, to
a bounded point-list drawn directly to the screen, replacing the
bitmap+mask approach entirely rather than trying to make the masked-bitmap
draw itself faster.

### 3. Level-select circles rendered fully black instead of a filled disc with a white ring outline

**Report**: "on the level select screen the circles are all drawn fully
black while it should have a thick white outline." `level_select/draw.c`
draws each level node the obvious way - `fillEllipse(...)` for the black
disc, then `drawEllipse(..., stroke, 0, 0, lineColour)` for the ring on
top, using `startAngle=0, endAngle=0` to mean "the whole circle" (the
idiomatic way to draw a plain circle outline with this API).

**Root cause: a genuine, general, previously-unknown shim bug, not
specific to this game.** Real Playdate's own documented convention -
confirmed directly against the reference `Playdate_Api_SDL2`
implementation's `drawEllipseRGBASurfacePlaydate`, which has an explicit
`full_ellipse = (startAngle==0 && endAngle==0)` special case in its own
code - is that equal start/end angles mean "draw the whole ellipse", not a
zero-width arc. `shim/pd_impl.h`'s `pd_impl_drawEllipse`/
`pd_impl_drawEllipseArc` never implemented that special case: a zero-width
angle range was taken completely literally, and the arc-drawing loop's own
`segments = max(2, ...)` floor meant it still ran, landing both of its
"segments" on the exact same single point - a near-invisible dot, not a
circle outline. Since `fillEllipse` already, correctly, always fills the
whole ellipse regardless of angle, a filled-then-outlined circle looked
exactly like a plain solid disc with no visible ring - matching the report
precisely.

**Fixed at the shim level** (`shim/pd_impl.h`'s `pd_impl_drawEllipse`):
equal (within float tolerance) start/end angles now normalize to a real
`0..360` sweep before reaching the arc-drawing code, matching real
hardware exactly. General fix - benefits any future port using this same
common call shape, not just this game. Full write-up (including why no
other current game in the catalog needed a rebuild) in the top-level
`CLAUDE.md`. Verified visually: the level-select screen's circles now show
a correct white ring around their black fill.

### 4. Compass HUD collapsed to a flat white circle after the grey→white sweep

A blanket "replace every grey pattern draw with solid white" pass (direct
user instruction, applied after several other patterns in this game were
found rendering as garbage tints - see the shim bug below) simplified the
direction-compass HUD's middle disc layer from a grey10 dither to
`kColorWhite` - but its outline ring AND its direction arrow were both
still hardcoded to `kColorWhite` too, so once the disc beneath them was
also solid white, both became invisible against it. Fixed by recoloring
the outline and the 3-line arrow to black - `draw_ui.c`'s `drawHUD()`.
Two separate but same-class bugs, found one after the other by the user
actually looking at the rebuilt HUD.

### 5. Screen-transition wipe: fillPolygon never had ANY pattern-color support, then its pattern was invisible even after adding it

Two real bugs stacked on this one effect. First: `pd_impl_fillPolygon`
(`shim/pd_impl.h`) had ZERO pattern-color handling - not even the
majority-vote approximation every other fill primitive already had - so
the wipe's `grey10` pattern was always rendering as a meaningless garbage
tint (its own array pointer misread as a raw color int), which is why the
blanket grey→white sweep replacing it with solid white didn't look wrong
at the time. Fixed by adding a real (if approximate, matching
fillRect/hspan/vspan's own fidelity) pattern-aware polygon scanline fill
to `shim/pd_impl_context.h`, dispatched from `pd_impl_ctx_fillPolygon`
alongside its existing solid-color path.

Restoring the wipe's pattern color then STILL showed nothing - root-caused
with a temporary debug-marker build (not guesswork): the new fill code was
genuinely computing valid spans and issuing real draw calls, but
`grey10`'s actual bit pattern (`0x88, 0x00, 0x22, 0x00...`) is a sparse
~10%-density dither. The majority-vote approximation collapses a whole row
to whichever bit is more common - for anything this far under 50%, that's
ALWAYS black, and black-on-black against this scene's space background is
invisible. Same failure class already documented for `games/worm`'s
`kColorGrey2` cave walls - not a bug in the new fill code, an inherent
limit of the majority-vote technique for any low-density pattern on a dark
background. Fixed in `games/spaceshipment/src/utils/transitions.c` by
replacing the pattern's bytes with a real 50/50 alternating checkerboard
(`0xAA`/`0x55`) - an exact 4-vs-4 tie on every row, which
`pd_impl_ctx_patternRowMajorityBit`'s own tie-break rule (alternate by
absolute screen row parity) turns into a genuine, visible checkered dither
instead of collapsing to one flat color. Renamed `grey10` to
`grey50checker` to match what it actually looks like now.

## Known remaining issue: intermittent tutorial-toast rendering

The level-select screen's own text (`Level 1`/`0 attempts`, drawn via
`level_select/draw.c`'s `drawTextBox()`) and the in-level tutorial toast
(`level/toasts.c`, e.g. "Aim with the crank, then press Ⓐ...") both render
correctly and completely in the majority of verification screenshots taken
this session (see the screenshots list below) - but a small number of
otherwise-identical automated test runs showed the toast box empty or
missing text at the exact same game state. Extensive bisection (disabling
every other draw call in `drawLevel()`, moving the same debug print to
different points in the frame's draw-call sequence, testing plain
BIOS-font vs custom-font text at the same screen position) narrowed this
to something specific to the exact SEQUENCE POSITION within a single
frame's draw calls in `kStateAiming` - text (and in some runs, even a
plain `fillRect`) drawn at that late point in the sequence sometimes fails
to appear, while the IDENTICAL draw call at the very start of the same
function always works. This was not fully root-caused in the time
available for this port - it did not reproduce in the final clean build's
own verification screenshots (see `screenshots/04_gameplay_toast.png`,
captured after both fixes above, showing the toast box and all 3 lines of
its text rendering correctly), so it may be a genuine intermittent
rendering-order/timing sensitivity rather than a deterministic bug, but is
recorded here honestly as unresolved rather than claimed fixed. Worth a
closer look in a future session if it recurs.

## Verification

Verified via the WebEmulator+Puppeteer workflow, served from a private
session-local scratch directory (not the shared `WebBuild/` folder - a
confirmed, repeatedly-hit hazard documented elsewhere in this project),
with an `md5sum` check before every screenshot to confirm the served ROM
matched the just-built file.

- **Title screen**: "SPACESHIPMENT" title art, the starfield background
  with twinkling stars and a flyby sprite, and (after the white-box/toast
  fixes) a correctly-boxed "Ⓐ Play" prompt.
- **Level-select screen**: lock icons, connecting lines between level
  nodes, and the selected level's full name ("Level 1") + attempt count
  ("0 attempts") in white text boxes.
- **Real in-level gameplay** (level 1, "Level 1"): the mothership, the
  player ship, a real planet rendered with its correctly-scaled rotating
  texture, the target (pulsing dashed-circle outline), a live
  gravity-predicted trajectory preview line that responds to aim
  direction/power state, the direction/power HUD indicators, and the
  in-level tutorial toast text.
- **Real launch + flight**: switching from direction-aim to power-aim mode
  (confirmed via the "1 2 3 Power" HUD indicator and the power-arrow
  overlay appearing), then launching - confirmed the ship leaves its
  aiming position and moves under real physics (no longer showing the
  aiming-mode trajectory preview line), demonstrating the core
  gravity/thrust gameplay loop is intact end-to-end.
- No crashes, no hangs, across the full sequence above after the two fixes.

### Screenshots (`screenshots/`)

- `01_title.png` - title screen: art, starfield, flyby sprite, boxed "Ⓐ Play" prompt.
- `02_levelselect.png` - level-select screen: lock icons, connecting lines, full "Level 1"/"0 attempts" text.
- `03_gameplay.png` - level 1 in aiming state: ship, planet, target, and the trajectory preview drawn as a
  solid white line (the drawLine pattern-color fix - see "Performance" above).
- `04_gameplay_toast.png` - level 1 with the full 3-line tutorial toast and the direction/power HUD visible together.
- `05_flying.png` - post-launch: the ship has left its aiming position, moving under real gravity/physics.
- `06_perf_overlay_flying.png` - the WebEmulator's F6 CPU/GPU overlay during real sustained flight, showing
  CPU at 79% (yellow, below the 90% red threshold) instead of the pre-fix flat 100% (red) - taken alongside
  the off-screen player-distance indicator and "2x speed" badge, confirming this is genuinely mid-gameplay,
  not an idle screen.

## Files

- `tools/gen_levels.py` - bakes all 50 real `.obl` files into one embedded
  binary blob + a generated `src/level_data.h` (record layout, level
  names, background-image flags).
- `tools/gen_rock_backgrounds.py` - pre-flattens the 19 `.rok` rock-mask
  sidecars into ordinary background PNGs at build time.
- `tools/repack_planets.py` - repacks the 8 planet mass-tier animation
  tables into a uniform 8x7/128px-capped grid, generating
  `src/planet_data.h`.
- `tools/fnt_to_widths.py` - extracts per-glyph advance widths from the 2
  real bundled `.fnt` metrics files into `src/font_data.h`.
- `tools/gen_engine_sounds.py` - synthesizes the 2 replacement engine/UI
  sounds (see "PDSynth replaced" above) as build-time WAV assets.
- `tools/gen_vircon_assets.py` / `tools/fix_includes.py` /
  `tools/strip_f_suffix.py` - one-shot code generators/fixers used while
  porting (not meant to be re-run), kept for provenance.
- `../../scripts/profile_spaceshipment.js` - the F6 CPU/GPU perf-overlay
  profiling helper used for the "Performance" investigation above (reads
  the overlay's own `cpu-text`/`gpu-text` DOM content directly through
  Puppeteer rather than inferring load from screenshot colors); reusable
  for any future performance investigation in this game.
