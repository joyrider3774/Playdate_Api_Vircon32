# Worm — Vircon32 port

A port of [Worm](https://github.com/joyrider3774/worm_playdate) (a Flappy-
Bird-style "steer a worm through a scrolling tunnel, dodging obstacles and
collecting pickups" game for Playdate, 5 game modes) to the Vircon32
fantasy console, built on this project's shim (`../../shim/`). Real,
previously-unmodified upstream C source (`main.c`/`Worm.c`/`Worm.h`/
`SaveData.h`, ~800 lines).

Verified working end-to-end via the WebEmulator+Puppeteer workflow: title
screen ("WORM" + instructions + mode/seed selector), A/B start a run,
READY/GO! countdown, real gameplay (worm trail, gravity via A/B, obstacles,
scrolling tunnel, score/high-score HUD), crash back to title on collision -
all rendering with a real, correctly re-inked SpaceMono-Bold font (see
below).

## Dialect conversions

Standard, previously-established classes of change (see
`VIRCON32_C_DIALECT.md` and every other `games/*/README.md`):

- **`#include <pd_api.h>` (angle brackets)** → `#include "pd_api.h"` - no
  angle-bracket includes on this platform at all.
- **`0b10101010`-style binary literals** (the 3 `LCDPattern` globals,
  `kColorGrey`/`kColorGrey2`/`kColorGrey3`) → hex literals - confirmed no
  binary-literal syntax exists here since the pdxlander port.
- **`typedef struct {...} SDL_FRect;` / `typedef struct {...} SDL_Point;`**
  (fully anonymous structs, no tag at all) → bare, non-typedef'd TAGGED
  structs - this dialect rejects a completely anonymous struct outright,
  and the bare tag is directly usable as a type once defined anyway, so no
  typedef was needed either.
- **Global arrays** (`tunnelParts`/`playerTrail`/`obstacles`/
  `collectibles`) use this project's own `Type[N] name` declaration order.
- **`const char*` → `int*`, `size_t` → `int`** throughout.
- **`(LCDColor)kColorGreyN` → `(LCDColor)&kColorGreyN[0]`** (matches
  `games/pdxlander`'s own established LCDPattern-to-LCDColor cast idiom -
  an implicit array-decay-then-cast-to-int doesn't compile in one step
  here).
- **`pd->system->addMenuItem(..., menuItemCallback, ...)` → `&menuItemCallback`**
  (mandatory `&function` for every callback registration).
- **`pd->system->formatString(...)`** (doesn't exist on this platform at
  all) → Vircon32's real `itoa()` plus manual `strcpy`/`strcat` into small
  fixed stack buffers - including the two call sites that patched a single
  character into the formatted result (`Text2[13] = 'A' + gameMode;`),
  which still work identically against a plain stack buffer. Every
  `pd->system->realloc(Text, 0)` cleanup that went with the old
  heap-allocated `formatString` result is gone - a stack buffer needs no
  free.
- **`checkCollision()`'s 4 ternary expressions** (a plain max/min AABB
  intersection test) → if/else - no ternary operator on this platform at
  all (established since the KaesuGaesu port).
- Confirmed along the way (not needed here, but tested since this file
  leans on it): **plain multi-declarators on one line work fine**
  (`int score = 0, numTunnelSections = 0, ...;`, `PDButtons currButtons,
  prevButtons;`) - only a *pointer* multi-declarator (`int* a, *b;`) is
  rejected (confirmed by a standalone probe before trusting this file's
  many multi-declarator globals unmodified).

## `drawTextColor()`: rewritten, not just syntax-converted

Upstream's `drawTextColor()` builds colored text by rendering BLACK text
into a `pushContext`'d mask bitmap, then compositing that mask onto a
solid-color fill via `setBitmapMask`. This shim's `pushContext` target
**does not support `drawText` at all** - a documented, deliberate no-op
(`shim/pd_impl_context.h`: drawing into a CPU-side pixel buffer needs its
own software text-rendering path this shim doesn't have) - so upstream's
whole masking trick silently draws nothing when ported as-is.

Every single call site in this game asks for the exact same thing - plain
white text on this game's black background, `color=kColorWhite`,
`inverted=false`, always. So instead of trying to reproduce the masking
trick, the game's own bundled font (`Source/fonts/SpaceMono-Bold-table-24-
29.png`, confirmed via direct pixel inspection to be pure opaque-black ink
on a fully transparent background - the same 2-color RGBA shape as every
other Playdate glyph-table PNG already used in this project) was
**recolored at bake time** - opaque black pixels became opaque white,
alpha/transparency left untouched (`src/vircon_assets.c`'s own header
comment has the full reasoning). A REGISTERED custom font always draws in
its own baked ink color regardless of draw mode (`pd_impl_text.h`'s own
documented behavior, the same fact behind the "black-on-black" bugs found
in the pdxlander and playing-with-blocks ports) - so with the ink itself
now baked white, plain `drawText()` produces the right on-screen color
directly, with no runtime masking needed at all. `drawTextColor()` was
simplified to just call `setFont`+`drawText`; its `color`/`inverted`
parameters are kept in the signature (so no call site needed editing) but
are no longer used.

## Real shim bug found and fixed: pattern-color `fillRect` was O(height) again

**Symptom found during verification**, not reported by a user this time:
after the button-latch fix (see below) got the title screen and countdown
rendering correctly, actual gameplay took **multiple real seconds per
frame** in the WebEmulator - reproducibly measured by screenshotting every
300ms after pressing A/B and finding the FIRST rendered gameplay frame
(tunnel + "READY" text) didn't appear until ~2.4 real seconds later, way
past this platform's own frame budget.

**Root cause**: `shim/pd_impl_context.h`'s `pd_impl_ctx_fillRect()` already
had a real O(1) fast path for a plain solid color (one `draw_filled_rectangle`
GPU call for the whole rect, fixed during the pdxlander port) - but that
fast path explicitly excludes pattern colors, which fall through to the
original per-ROW `pd_impl_ctx_hspan` loop, i.e. one GPU draw call per pixel
of the rectangle's HEIGHT. This game's scrolling tunnel draws its walls as
pattern-filled rects (`kColorGrey2`) - up to ~90 tall rects, freshly
redrawn, every single frame, continuously - a real O(height) GPU-call
storm on the single most performance-sensitive part of the whole game,
missed when the solid-color fast path was originally added because a
pattern fill "looked like it genuinely needed per-row work" (true for
reproducing an exact per-pixel dither, false for the majority-vote
*approximation* this shim already uses instead - see the section below).

**Fix** (`shim/pd_impl_context.h`): `pd_impl_ctx_patternRowMajorityBit()`'s
result only ever depends on `y & 7` (the pattern repeats every 8 rows, and
its only other input is already implied by that). `pd_impl_ctx_fillRect()`
now precomputes all 8 possible per-row outcomes ONCE per call, then
coalesces consecutive rows that vote the same way into a single
`draw_filled_rectangle` GPU call instead of one call per row. For a
pattern where every row happens to vote the same way - which is exactly
what this game's own `kColorGrey2`/`kColorGrey3` do (see below) - a tall
pattern-filled rect now costs exactly ONE GPU call, identical to the
plain-solid-color fast path. For a genuinely alternating pattern (e.g.
`games/pdxlander`'s checkerboard control panel) this can only match the
old per-row cost, never exceed it - a run boundary at every single row is
still just one draw call per row, same as before.

**Verification**: re-ran the same 300ms-interval screenshot sequence after
the fix - the first gameplay frame (tunnel + "READY") now appears in the
FIRST sample (within 300ms of the button press), down from ~2.4 seconds.
Regression-checked `games/pdxlander` (the one other real consumer of
LCDPattern fills, and specifically a GENUINELY alternating pattern, the
harder case for this fix) - recompiled clean and re-screenshotted its
control-panel checkerboard, confirmed still rendering as a correct
alternating stripe pattern, not collapsed or visually broken by the
coalescing change.

## Real bug found and fixed: tunnel walls were invisible (session, follow-up)

**User report**: "the cave of the level is not visible."

**Root cause**: this shim's pattern-fill rendering on the real GPU/screen
path is a **majority-vote approximation**, not exact per-pixel dithering
(added during the pdxlander port, see `pd_impl_ctx_patternRowMajorityBit`'s
own header comment) - each 8-pixel pattern row collapses to whichever bit
(black or white) is more common among its visible pixels, trading exact
dithered texture for a bounded, cheap draw cost. `kColorGrey2` (this
game's original tunnel-wall pattern) has only 2 of its 8 bits set per row -
a clear minority - so EVERY row in the pattern majority-votes to solid
BLACK, on this game's already-black background: the tunnel walls were
collision-correct (crashing into one still ended the run correctly) but
100% visually indistinguishable from the background, exactly matching the
report.

**Fixed** (`src/Worm.c`'s `drawTunnel()`) by switching the tunnel-wall
fill from the `kColorGrey2` pattern to plain `kColorWhite` - a genuine,
solid, clearly-visible color against the black background, at the user's
own direction once the tradeoff (exact per-pixel dithering on the GPU path
would cost one draw call per pixel for a pattern this sparse, the same
O(width) blowup class already found and fixed once for real elsewhere in
this shim) was on the table. `kColorGrey3` (obstacles, 6/8 bits set - a
clear majority, majority-votes to solid WHITE) was left unchanged - it
already reads fine against the black background and was never part of the
report.

## Asset pipeline

- **Font**: `SpaceMono-Bold`, this game's own real bundled font
  (`Source/fonts/SpaceMono-Bold-table-24-29.png`/`.fnt`) - recolored (ink
  black → white, alpha untouched) as described above before baking. Only 6
  rows (96 cells >= 95 ASCII glyphs actually used) of the source table
  PNG's real 38 rows are registered, matching the same "register only
  what's looked up" convention as every other font in this project.
  Per-glyph advance widths via `tools/fnt_to_widths.py` (unmodified copy of
  the script from `games/bullethell/tools`) - Space Mono is (as its name
  says) genuinely monospace, every glyph is 12px wide.
- **No images, no sound** - this game draws everything with vector
  primitives (`fillRect`/`drawLine`) and plays no audio at all; grepped
  the actual source to confirm before deciding not to bake anything for
  either.
- **Save data**: `pd->file->open/read/write/close("worm.dat", ...)` needed
  no changes at all - already matches this shim's own real (named,
  multi-file) memcard-backed save API 1:1 (`shim/pd_impl_file.h`).

## Build

```
cd games/worm
Make.bat
```

Produces `bin/worm.v32`. Same toolchain/workflow as every other game in
this project (see the root `CLAUDE.md`).
