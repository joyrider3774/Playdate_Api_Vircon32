# Puzzle Land — Vircon32 port

A port of [Puzzle Land](https://github.com/joyrider3774/puzzleland_playdate)
(a Playdate remake of *Daedalian Opus* for Game Boy) to the Vircon32 fantasy
console, built on this project's shim (`../../shim/`). Real, previously-
unmodified upstream C source (~3,170 lines across `puzzleland`/`commonvars`/
`pd_helperfuncs`/`sound`/`gameobjects` (`CHand`/`CFairy`/`CPlayer`/`CCloud`/
`CSpaceShip`/`CStageBlock`/`COptionsSelector`/`CPasswordSelector`/
`CStageSelectSelector`/`CTitleScreenSelector`)/`gamestates` (`intro`/
`titlescreen`/`oldmanspeaking`/`passwordentry`/`options`/`stageselect`/
`game`/`gamecommon`/`stageclear`/`nextstage`/`credits`)), plus all 36 real
bundled levels and all 4 real bundled fonts.

Verified working end-to-end via the WebEmulator+Puppeteer workflow: the
intro screen, title screen (real Asheville-Sans-14-Bold font), the tutorial
("Old Man Speaking") dialogue with the animated fairy sprite, the between-
stage walking sequence (player sprite-strip animation, moving clouds, a
building with the level number), real gameplay (level 1's puzzle board,
block pickup/drop, the HUD), Options, Password entry, and Credits.

## Level data: no filesystem needed at all, not even a workaround

Upstream reads one comma-separated `levels/levelN.lev` text file per level
(36 files) off a real filesystem this platform doesn't have (CLAUDE.md
point 3 - only `PD_FILE_MAX_NAMED_FILES` (8) flat named memory-card files,
nowhere near 36). Rather than trying to shoehorn 36 levels into 8 named
files (which wouldn't fit) or writing a new CSV-parsing embedded-data tool,
**this port checked for prior art first, per direct instruction**:
`C:\github\puzzleland_vircon32` - a real, already-shipped NATIVE (non-
Playdate) Vircon32 port of this exact same game, by the same upstream
author, already solving this identical problem. Its `commonvars.h` embeds
all 36 levels as one pre-parsed binary blob:
```c
embedded int[Cols*Rows*36] levels = "assets\\levels\\levels.dat";
```
one 32-bit word per board CELL (not per source character - already parsed
from the original CSV text at prepare-time, not at runtime), indexed as
`levels[(Level-1)*(Cols*Rows) + (X*Rows+Y)]` - `Level` is 1-based here,
matching upstream's own `level1.lev`..`level36.lev` file-numbering scheme
exactly (confirmed by tracing every place `Level` is assigned: title screen
sets `Level=0` for the tutorial/first level, password entry and stage select
both assign `Level` directly from a 0-based table/selection index, and
`NextStageLevel0`/`NextStageLevel1to35` both `Level++` right before the
matching `GSGameInit` - so `LoadLevel()` only ever runs with `Level` already
in `1..36`).

This binary (`assets/levels/levels.dat`, 46,080 bytes = 20×16×36×4) was
**reused directly, byte-for-byte, from that sibling project** - not
regenerated - after spot-checking its first ~80 elements against upstream's
own `level1.lev` CSV text (`0,0,...,4,4,4,0,...`) to confirm the encoding
and cell ordering actually match before trusting it. `game.c`'s `LoadLevel()`
was rewritten (not just syntax-converted) to index straight into this ROM
array - `pd->file` is never touched for level data at all, only for the one
real save file (`settings.dat`, sound/music on-off).

## Real bug found and fixed (user-reported, this session): HUD text invisible in gameplay

**Report**: "Room:" and "Time:" text at the top of the gameplay screen
didn't show up.

**Root cause, confirmed by direct pixel inspection of a native-resolution
capture** (not guessed): `DrawPanel()`'s HUD strip sits on the black band at
the very top of `roombackground.png` (logical y 0..34 - confirmed by
inspecting the actual PNG, which is genuinely solid black there, matching
`Game()`'s own `clear(kColorBlack)`). Upstream requests
`kDrawModeInverted` here specifically so the text renders WHITE against
that black strip. This shim's registered custom fonts (Ash included) always
draw their own baked ink color regardless of the requested draw mode -
`setDrawMode` is real bookkeeping only (`shim/pd_impl_bitmap.h`'s own header
comment; first documented hitting this exact class of bug in
`games/playing-with-blocks` and `games/pdxlander`) - so "inverted" white
text silently rendered in Ash's actual baked color, black, on a black
background: genuinely invisible, confirmed via a `canvas`-clipped, native-
resolution WebEmulator screenshot (a scaled screenshot alone made this easy
to misread as "maybe just too small to see" - zooming into the true-
resolution capture showed pure black with no pixel variation at all, ruling
that out).

**Fixed** the same way `games/playing-with-blocks` and `games/pdxlander`
fixed the identical problem: `DrawPanel()` now draws a small white filled
rect (sized from the real `getTextWidth`/`getFontHeight`) behind each piece
of HUD text before drawing the (black-ink) text on top - a highlighted
label instead of literal inverted-color text, but genuinely visible against
the black HUD strip. Verified visually: "Room Number: 1" and
"Time: 00:00:03" both now render as legible black-on-white labels at the
top of the gameplay screen.

## Simplified per user instruction (two rounds): the intro screen

Upstream's `intro.c` composites two images (`graphics/intro`,
`graphics/title`) via `pd->graphics->copyFrameBufferBitmap()` +
`pushContext`+`setBitmapMask`+`fillRect`, wiping a growing rectangular
window across a mask bitmap to fade one image into the next, then shows a
second "preview" image before handing off to the real title screen. This
was first ported **faithfully and working** (`copyFrameBufferBitmap()`'s
three canvases replaced with `newBitmap(WINDOW_WIDTH, WINDOW_HEIGHT,
kColorClear)` - real, writable pixel-buffer bitmaps, since all three get
fully overwritten via `pushContext`+`clear` before their captured
framebuffer content is ever used for anything; `pushContext`/
`setBitmapMask`/`fillRect` all real, working, unmodified).

After review builds, **the user asked for two simplifications in
sequence** - neither root-caused as broken, both direct "just make it
simpler" instructions:
1. Remove the crossfade/mask effect outright - show each intro bitmap
   plainly.
2. Drop the second intro image entirely - show only `graphics/intro`
   (the "Willems Davy aka Joyrider3774 Presents..." screen), then go
   straight to `GSTitleScreenInit`.

`intro.c` now loads only `Pict2` (`graphics/intro`), shows it via one plain
`drawBitmap` for a fixed 90-frame duration (or until A/B is pressed), and
transitions directly to the title screen - no `Pict1`/`Pict3`/`Pict5`/
`Pict6`, no fade, no second screen. Confirmed visually: a screenshot at
~6.5s shows the plain intro bitmap with no compositing artifact, and a
second screenshot at ~12.5s (well past the 3-second intro duration, with no
second intro screen to wait through) already shows the real title screen.

## Dialect findings this session

- **A `*/` inside comment PROSE closes the block comment early, even mid-
  sentence** - `commonvars.h`'s own header comment originally read
  `` `Screen`/`font` (LCDBitmap*/LCDFont* externs... `` (a `*` immediately
  followed by `/`, from listing two pointer types back to back) - silently
  ended the comment right there, turning the rest of the file into live
  code; the real compile error surfaced several lines later on an unrelated
  backtick. Same bug class already documented in `games/sokoban`'s own
  README - worth grepping any header comment for a stray `*/` first when an
  error location looks unrelated to anything actually wrong nearby.
- **`'\0'` is not a recognized escape sequence on this dialect - it silently
  parses as the plain character `'0'` (value 48), not the null terminator
  (value 0)** - a real, silent miscompile risk already documented in
  `games/waternet`'s README, hit again independently here
  (`oldmanspeaking.c`'s page-break parsing, `passwordentry.c`'s password
  buffer). Fixed by using plain integer `0` everywhere a null terminator was
  needed, and an empty string literal `""` (not `"\0"`) for a from-scratch
  single-character buffer initializer.
- **`LCDBitmap *Pict1, *Pict2, *Pict3, *Pict5, *Pict6;`** (a POINTER multi-
  declarator, repeating `*` before each name) **fails** ("expected
  identifier") - the established fix (`Type* a, b, c;`, no repeated `*` -
  ALL of them are pointers under this dialect's multi-declarator rules)
  applied once more, this time inside `intro.c`'s own global declarations
  rather than a header.
- **Comparing a `void*` menu-callback `userdata` against a typed pointer
  global's address (`userdata == &menuItem1`) needs an explicit `(void*)`
  cast** - fails otherwise ("invalid operands for equality comparison").
  Same fix already established in `games/sokoban`'s and `games/blips`'s own
  `Menus.c`.

## Asset pipeline

- **39 graphics textures**: 36 single-region bitmaps (`registerBitmap`) +
  3 sprite-strip tables (`registerBitmapTable`) - `graphics/ryf-player`
  (19-frame walk-cycle strip) and `graphics/ryf-fairy` (2-frame animation),
  both pre-existing upstream assets that needed the table conversion because
  upstream cropped individual frames out of them via `DrawBitmapSrcRec()`
  (a runtime clip-rect crop that doesn't actually clip a ROM-texture bitmap
  on this shim - the same class of fix already documented in
  `games/rubido`'s/`games/sokoban`'s own READMEs) - plus a genuinely NEW
  synthesized table, `graphics/bridge-frames` (see below).
- **3 real bundled fonts**: `Asheville-Sans-14-Bold` (already contiguous
  ASCII order in its `.fnt` file, baked the same way as every other port
  using this font in this project) and `Mini Sans`/`Mini Sans 2X` (see the
  font-reordering section below). `Nano Sans` is loaded by the game
  (`LoadFonts()`) but never actually selected via `setFont()` anywhere -
  confirmed by grep - so it's left unregistered on purpose; `loadFont()` on
  an unmatched path falls back to this shim's BIOS font, which is harmless
  here since it's never drawn.
- **15 sounds**: 10 SFX + 5 music tracks.
- **1 embedded level database**: see above.

### A synthesized asset: the bridge reveal effect

`nextstage.c`'s "bridge being drawn" animation calls `DrawBitmapSrcRec()`
with a progressively WIDER crop (0, 5, 10, ... up to the bridge's full
113px width, 24 distinct steps) of one static 113×16 image - not a set of
pre-existing animation frames like the player/fairy case above, so there
was no upstream frame table to just register. Solved the same way in
spirit (precompute at build time instead of cropping at runtime) but by
**synthesizing** the 24 needed frames: `tools/gen_bridge_frames.py` builds
`assets/graphics/bridge-frames.png`, a 6×4 grid where frame *i* is the full
113×16 canvas with columns past that frame's reveal width made fully
transparent, registered as a real `LCDBitmapTable` (`pd_impl_gfx_
registerBitmapTable`, 6 columns × 4 rows so the strip stays well under
Vircon32's 1024px max texture dimension - a 24-wide single-row strip would
have been 2712px). `nextstage.c`'s reveal logic now just advances a frame
index (`BridgeDrawnWidth/5`, clamped to 23) and calls `getTableBitmap`+
`drawBitmap` - one small, deliberate simplification from upstream's exact
frame timing (upstream's own loop lags one step behind except on its final
frame, which snaps straight to full width; this port just advances-then-
draws every step) that's purely cosmetic in a reveal that completes in
under a second either way.

### The font-reordering technique (new to this project)

`Mini Sans`/`Mini Sans 2X`'s real `.fnt` files list their ~101 glyphs in a
CUSTOM, non-ASCII order (`space, ., A, B, T, a, b, c, ...` then a block of
digits/uppercase/symbols, then a handful of decorative non-ASCII extras at
the end) - unlike `Asheville-Sans-14-Bold`'s `.fnt` (already contiguous
ASCII 32..126, portable with the existing `tools/fnt_to_widths.py` +
a plain `png2vircon` bake, same as `games/rubido`). `shim/pd_impl_text.h`'s
`registerFont()` only understands a CONTIGUOUS ASCII range mapped row-major
onto a table image - it has no per-glyph remapping concept - so these two
fonts' tables couldn't be baked as-is.

`tools/reorder_font.py` (new) rebuilds a genuine ASCII-ordered glyph-table
PNG instead of extending the shim: it reads the `.fnt` file's own
(non-ASCII) declared order to find each glyph's SOURCE cell, then crops and
re-pastes each of the 95 printable ASCII codepoints present in the source
set into its correct ASCII-ordered DESTINATION cell (any codepoint missing
from the source set - none were, for either font - would be left
transparent; the handful of source glyphs beyond ASCII 126 are simply
dropped, confirmed unused by this game's own text). Verified both
rebuilt tables (144×60 and 288×120, 16 cols × 6 rows) render correctly
end-to-end (Options screen digits/letters, Password entry's A-Z grid, the
Room Select list).

## Build

```
cd games/puzzleland
Make.bat
```

Produces `bin/puzzleland.v32`. Same toolchain/workflow as every other game
in this project (see the root `CLAUDE.md`). Note: this game's 5 bundled
music tracks are long (several minutes combined), so the packed ROM is
much larger than most other ports in this project (~130MB, mostly music -
Vircon32's word-per-sample audio encoding is ~4x the size of the source
WAV files) - expect a correspondingly longer WebEmulator boot/load time
when testing.
