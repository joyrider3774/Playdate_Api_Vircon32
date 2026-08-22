# Rubido — Vircon32 port

A port of [Rubido](https://github.com/joyrider3774/rubido_playdate) (a Peg
Solitaire game for Playdate, 4 difficulty levels) to the Vircon32 fantasy
console, built on this project's shim (`../../shim/`). Real, previously-
unmodified upstream C source (~1,400 lines across `main`/`rubido`/
`commonvars`/`cboardparts`/`cpeg`/`cselector`/`cmainmenu`/`sound`/
`pd_helperfuncs`).

Verified working end-to-end via the WebEmulator+Puppeteer workflow: title
screen (centered 320-wide play area, "New Game"/"Credits" menu), difficulty
select (4 real movement-rule diagrams), and real interactive gameplay -
moving the cursor, selecting a peg, jumping it over an adjacent peg into an
empty hole, the jumped-over peg correctly removed, Moves/Pegs-Left/Moves-
Left HUD all updating correctly.

## Dialect conversions

Standard, previously-established classes of change (see
`VIRCON32_C_DIALECT.md` and every other `games/*/README.md`):

- **`typedef struct CBoardParts CBoardParts;`-style opaque forward declares**
  (the standard ANSI-C idiom, used repeatedly across `commonvars.h`/
  `cboardparts.h`/`cpeg.h`) - confirmed by a standalone probe to fail
  outright (`struct Name` on the right-hand side of a typedef is a USE
  site, illegal under this dialect's "struct is a definition-only keyword"
  rule). Replaced with a bare forward declare, `struct Name;` - no typedef
  needed at all. A second probe confirmed repeating the same bare forward
  declare across many separately-#include-guarded headers (this game's own
  structure, and every other joyrider3774 game ported since) is a harmless
  no-op even after the real definition has already been seen elsewhere, so
  no cross-file deduplication effort was needed.
- **POINTER multi-declarators** (`extern LCDBitmap *IMGCredits,*IMGPeg,...;`,
  `extern PDMenuItem* menuItem1, *menuItem2, *menuItem3;`) → one `extern
  Type* name;` line each - confirmed by probe that unlike a plain
  (non-pointer) multi-declarator line, which this dialect handles fine
  (`PDButtons prevButtons, currButtons;` needed no change at all), a
  POINTER multi-declarator fails ("expected identifier").
- **Circular header `#include`s** (`commonvars.h` ↔ `cselector.h`, real C
  tolerates this fine via include guards) → dropped the cross-references
  entirely in favor of forward declares + amalgamation ordering, matching
  the convention every other port in this project already uses.
- **`CSelector_GetSelection`/`CSelector_GetPosition` returning `SPoint` BY
  VALUE** (2 words) - a hard compile error (`VIRCON32_C_DIALECT.md` §15.1).
  Converted to the out-pointer idiom; every chained
  `CSelector_GetPosition(GameSelector).X`/`.Y` call site in `rubido.c`
  needed a local `SPoint` temporary fetched immediately before use -
  deliberately NOT hoisted to the top of `Game()` and reused across
  multiple button-check blocks, since upstream's own code re-fetches the
  CURRENT position fresh on every call, which matters if two direction
  buttons are pressed in the same frame (an earlier block's
  `CSelector_SetPosition` call needs to be visible to a later block's
  fetch).
- **`unsigned int` → `int`**, **`const char*`/`const int` → `int*`/`int`**,
  **dropped every float-literal `f` suffix** (`0.7f` → `0.7`, matches
  `games/rubido/src/sound.c`) throughout.
- **`pd->system->formatString(...)`** (doesn't exist on this platform at
  all) → Vircon32's real `itoa()` plus manual `strcpy`/`strcat` into fixed
  stack buffers, same pattern as every prior port. `logPower()`'s CSV
  output (seconds + 2 floats) was simplified to integer-only (seconds
  only) rather than writing a general float-to-string formatter - that
  whole function is genuinely UNREACHABLE in practice (`BatteryMonitoring`
  is hardcoded `false` and never set anywhere else in the entire upstream
  source, confirmed by grep - Vircon32 has no battery hardware to monitor
  anyway). `mainLoop()`'s own FPS-overlay text (`showFps`, also hardcoded
  `false` and never toggled anywhere) got the same integer-truncation
  treatment for the same reason.
- **`userdata == &menuItem1`** (comparing a `void*` parameter against the
  address of a `PDMenuItem*` global directly) → `userdata == (void*)&menuItem1`
  - this dialect rejected the bare comparison ("invalid operands for
    equality comparison"), needing an explicit cast real C's implicit
    void*-with-any-pointer-type comparison would have allowed silently.
- **`playdate->display->setOffset(...)` → `playdate->graphics->setDrawOffset(...)`**
  (`src/main.c`) - two different real Playdate APIs, but this game only
  ever uses `display->setOffset` once, for exactly what
  `graphics->setDrawOffset` already achieves here: centering this game's
  320-wide logical play area on the 400-wide Playdate screen.
  `display->setOffset` is a documented no-op on this shim (no real
  hardware-level framebuffer panning exists on Vircon32);
  `graphics->setDrawOffset` is real and working (confirmed since the
  waternet port) - substituting the one that actually works achieves
  upstream's own visible intent instead of silently rendering flush
  against the screen's left edge. Confirmed visually: the title screen's
  bordered play area is genuinely centered in the WebEmulator screenshot.

## Real shim limitation found and fixed: `DrawBitmapSrcRec`'s runtime sprite-strip crop doesn't work

**Symptom found during verification**: the peg board rendered as a hollow
cross-shaped OUTLINE with a solid black interior - no visible pegs at all,
even though `CBoardParts_Draw`/`CPeg_Draw` were being called correctly
every frame.

**Root cause**: upstream's `pd_helperfuncs.c` has a `DrawBitmapSrcRec()`
helper that crops ONE 24x24 animation frame out of `peg.png`'s 168x24
7-frame horizontal strip via a `pushContext`+`setClipRect`+`setDrawOffset`
trick (draw the WHOLE bitmap shifted so only the desired crop region lands
inside a destination clip window). That trick needs the clip rect to
actually CONFINE the drawn pixels - but this shim's `drawBitmap`, for a
ROM-texture-backed bitmap, only uses the clip rect as a coarse bounding-box
accept/reject test (`pd_impl_ctx_boxVisible` in `shim/pd_impl_context.h`)
before issuing ONE UNCLIPPED GPU region-blit for the bitmap's FULL extent
(`shim/pd_impl_bitmap.h`'s `pd_impl_gfx_drawBitmap`: `select_region` +
`draw_region_zoomed_at`, no scissor/clip primitive is ever passed to the
GPU at all). With 45 pegs on the board, every single one drew the ENTIRE
168-wide strip (just shifted to a different, mostly-overlapping position
per peg), composited down to an unrecognizable outline instead of 45 clean
24x24 peg icons.

**Fix** (`src/cpeg.c`, `src/cpeg.h`, `src/commonvars.h`/`.c`,
`src/vircon_assets.c`): not by trying to make runtime clipping work, but
by using this platform's REAL, build-time per-frame region mechanism
instead - exactly the same fix `games/kaesugaesu` already established for
the same underlying class of problem (see that game's own README, "the
region system already lets many independently-addressable regions be
defined on the same texture"). `peg.png` is registered as a genuine
`LCDBitmapTable` (7 already-cropped frames via `pd_impl_gfx_registerBitmapTable`,
not one big strip needing a runtime crop) instead of a plain
`LCDBitmap` + runtime crop. `IMGPeg`'s type changed from `LCDBitmap*` to
`LCDBitmapTable*` throughout, `CPeg_Draw` now calls
`getTableBitmap`+`drawBitmap` per frame - drawing through the exact same
real, working, untruncated single-region GPU blit every other bitmap draw
in this whole project already relies on. `DrawBitmapSrcRec`/
`DrawBitmapScaledSrcRec` themselves were left unmodified (still real,
working primitives in their own right - just not usable for THIS specific
sprite-strip-cropping use case on this shim); nothing else in this game
calls them.

**Worth flagging for future ports**: this whole family of joyrider3774
games (`znax`/`sokoban`/`blockdude`/`blips`, still to be ported) shares
this exact `pd_helperfuncs.c` file verbatim, including `DrawBitmapSrcRec`.
Any of those that use it for sprite-sheet animation frames (not yet
confirmed) will need the same bitmap-table substitution.

**Verification**: after the fix, a long-enough post-input wait
consistently showed all 45 pegs rendering correctly (dithered texture +
circle, matching the real `peg.png` art) in both the difficulty-select
diagrams and actual gameplay; confirmed real, correct Peg Solitaire
mechanics (select → jump → remove) via a scripted play-through.

## Asset pipeline

- **16 images**: registered as single-region textures via
  `pd_impl_gfx_registerBitmap()`, except `peg.png` (7-frame bitmap TABLE,
  see above).
- **Font**: `Asheville-Sans-14-Bold`, this game's own real bundled font -
  drawn as-is (black ink, no recoloring needed, unlike `games/worm`'s
  font - this game only ever draws it as plain black text on a white/light
  background).
- **7 sounds** (6 SFX + 1 music track): all IMA ADPCM or 8-bit PCM WAV,
  both formats already confirmed working with `wav2vircon` by earlier
  ports in this project.
- **Known, documented (not fixed) upstream bug, ported faithfully**:
  `sound.c`'s `loadSoundFile(AudioSample* Sample, int* path)` reassigns
  its `Sample` PARAMETER (`Sample = pd->sound->sample->load(path);`) but
  since it's passed BY VALUE, this never actually propagates back to the
  caller's global `AudioSample*` variables (`SelectSound`/`GoodSound`/
  etc. - they're passed by value too, at every `initSound()` call site).
  A real, pre-existing upstream bug - its only consequence is that
  `deInitSound()`'s `FreeSample()` calls free the wrong (always-NULL, so a
  guarded no-op) pointer instead of the real loaded sample on shutdown;
  gameplay itself is entirely unaffected since the returned `SamplePlayer`
  already has the correct sample attached internally via `setSample()`
  before it's ever returned. Not fixed, since it's cosmetic-only (a
  harmless leak on a platform where "shutdown" barely exists) and fixing
  it wasn't asked for.

## Build

```
cd games/rubido
Make.bat
```

Produces `bin/rubido.v32`. Same toolchain/workflow as every other game in
this project (see the root `CLAUDE.md`).
