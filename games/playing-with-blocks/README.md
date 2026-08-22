# Playing With Blocks — Vircon32 port

A port of [Playing With Blocks](https://github.com/tylerhannan/playing-with-blocks)
(a Game Boy DMG-edition-inspired Tetris clone for Playdate) to the Vircon32
fantasy console, built on this project's shim (`../../shim/`). Real,
previously-unmodified upstream C source; the porting effort was almost
entirely dialect-syntax conversion (see below), plus two genuine shim-level
bugs found and fixed by playing the actual port.

Verified working end-to-end via the WebEmulator+Puppeteer workflow: title
screen (real ROM-baked title image) → Options screen (real hex Seed field,
Level/Music/SFX fields, all driven by a real custom Public-Pixel font at 8
different point sizes) → real Tetris gameplay (piece spawn/movement/
DAS-repeat/rotation/soft-drop/hard-drop/line-clear/score, Next-piece and
Score/Level/Lines/Seed HUD boxes, background music).

## Dialect conversions

All the same classes of change every prior port in this project has needed
(see `VIRCON32_C_DIALECT.md` and every other `games/*/README.md`), applied
throughout this game's ~10 source files:

- **No `enum` keyword at all, tagged or anonymous** — a genuinely new
  finding for this project. Every prior port's "no typedef'd anonymous
  enum" note undersold it: `typedef enum Piece { None = -1, O = 0, ... }
  Piece;` (a real, TAGGED C enum) fails with `expected a type` just as hard
  as an anonymous one. Confirmed with an isolated probe before converting
  anything. Every enum in this game (`Piece`, `Status`, `RunStatus`,
  `FormFieldType`, `TextColor`) became plain `#define` int constants,
  matching this shim's own established convention for its own enums
  (`pd_api_core.h`'s header comment).
- **`struct` is a definition-only keyword** (established during the
  pdxlander port) — every `struct Name` at a use site (self-referential
  member, cast, `sizeof`, variable declaration) had to drop the `struct`
  keyword and use the bare tag instead; only the DEFINITION itself
  (`struct Name { ... };`) keeps it. Caught two real instances by the
  compiler on the first build (`src/game.c`'s `GameState* gameState` and
  `sizeof(GameState)`), fixed immediately.
- **A self-referential struct with a plain data pointer member** (no
  function-pointer field) needs no forward declaration at all — the bare
  tag (`LoadedFont* next;` inside `struct LoadedFont { ... };`) just works,
  confirmed by probe. A self-referential struct that ALSO needs named
  function-pointer fields (`Scene`, with its `init`/`update`/`destroy`
  callbacks) still needs the 3-step forward-declare-then-typedef-then-define
  shape this project has used since pdxlander — the function-pointer
  TYPEDEFS need `Scene*` to already be a usable type before the struct body
  that defines them is written.
- **Array-typed function PARAMETERS never decay to a pointer** — a real,
  confirmed-by-probe finding new to this project. Real C lets
  `void f(Grid grid)` (where `Grid` is a 2D array typedef) receive an array
  argument as an implicit pointer; this dialect rejects it outright as an
  oversized (`>1 word`) by-value argument, the exact same error class as
  any other multi-word by-value struct. Fix: `MatrixGrid` (this game's
  `MatrixCell[24][10]` playfield typedef) became `MatrixGrid*` in every
  function signature that touches it, with every `matrix[r][c]` access
  inside those functions becoming `(*matrix)[r][c]`. A typedef of an array
  type itself also needed the project's own `Type[N] name` declaration
  order applied to the typedef line itself:
  `typedef MatrixCell[ROWS][COLS] MatrixGrid;`, not real C's
  `typedef MatrixCell MatrixGrid[ROWS][COLS];` (confirmed by probe - the
  latter fails to parse).
- **Array-typed EXPRESSIONS (not parameters) do decay to a pointer** when
  passed as a call argument or assigned to a pointer variable — confirmed
  by a separate probe, this is the flip side of the point above and matters
  a lot in practice: `int* point = points->points[i];` (indexing into a
  `int[4][2]` struct member to get a 2-element row) and
  `matrixRemoveRows(&state->matrix, state->roundCompletedRows.rows, ...)`
  (passing an `int[4]` struct member straight to an `int*` parameter) both
  work fine without any cast, exactly like real C.
- **By-value struct params/returns over 1 word** are a hard compile error
  (established since the very first pdxlander/Box2D work,
  `VIRCON32_C_DIALECT.md` §15.1) — this game needed the out-pointer idiom
  in three places: `MatrixPiecePoints matrixGetPointsForPiece(...)` (9
  words) became `void matrixGetPointsForPiece(MatrixPiecePoints* out, ...)`;
  `CompletedRows getCompletedRows(...)` (5 words) the same way;
  `Position determineDroppedPosition(..., Position pos)` (3-word by-value
  param AND return) became an in-place mutation of a `Position*` instead of
  a return, since the original algorithm just walked `pos.row` in a loop
  and handed the same struct back - no separate "output" was ever really
  needed. `canSettlePiece`'s `Position pos` parameter became `Position*`
  for the same reason (3 words > 1). Confirmed a whole-struct ASSIGNMENT
  (`field->dimensions = *dimensions;`, not crossing a function boundary) of
  an over-1-word struct compiles and works fine by probe - only the
  function-boundary crossing itself is capped, matching the established
  rule exactly, not a broader restriction on struct assignment in general.
- **`Dimensions` (4 ints)** — every `formCreateXxxField(Dimensions
  dimensions, ...)` by-value parameter became `Dimensions* dimensions`.
  Compound literals (`(Dimensions){ .x = 75, .y = 54, ... }`, upstream's own
  idiom at every call site) aren't legal syntax at all here (no C99
  compound literals/designated initializers) - replaced with a local
  variable, field-by-field assignment, then `&dim` at every call site.
- **`static` doesn't exist** (file scope or otherwise) — every
  `static`-qualified global/helper function across every file just drops
  the keyword. Since this whole game is one flat, single-translation-unit
  namespace (no linker), that turns real per-file scoping into a genuine
  duplicate-symbol risk: `titleScene.c`, `optionsScene.c`, and
  `boardScene.c` all defined their own `initScene`/`updateScene`/
  `destroyScene` upstream (fine in real C, `static` gave each one true
  per-file scope) — renamed to `titleScene_init`/`optionsScene_init`/
  `boardScene_init` etc. here to avoid a 3-way collision. Every other
  helper name in this game happened to already be unique across the whole
  amalgamation, so no other renames were needed.
- **`unsigned int` doesn't exist** — `src/rand.c`'s LCG (`seed =
  ((1103515245 * seed) + 12345) % 2147483648`) used both an `unsigned int`
  type AND a modulus literal (2147483648 = 2^31) one past `INT_MAX`, so
  neither survives unmodified. Fixed by recognizing `% 2^31` on an unsigned
  32-bit value keeps exactly the low 31 bits (masking with `0x7FFFFFFF` is
  bit-identical), so the whole generator becomes plain signed-`int`
  arithmetic plus a mask instead of a modulus - see `src/rand.c`'s own
  header comment for the full reasoning, including why this doesn't need
  to match real Playdate hardware's exact sequence, only be
  self-consistent (the Seed field/Replay button only need this shim's own
  RNG to reproduce itself).
- **No `formatString`/`strtoul`** — `formatString` doesn't exist in this
  shim's `playdate_sys` AT ALL (a deliberate, permanent removal, not a
  reduced-arity version like `logToConsole`), and Vircon32's `string.h` has
  no `strtoul`. Every `formatString` call site (font path building,
  HUD score/level/lines/seed text, the initial random seed string, debug
  log messages) was replaced with Vircon32's real `itoa()` plus manual
  `strcpy`/`strcat`, or a small hand-written helper
  (`optionsScene.c`'s `parseHexSeed()`/`writeHexByte()`,
  `boardScene.c`'s `formatHex8()`). The hex helpers specifically use
  shift/mask (`(value << 4) | digit`, `(value >> shift) & 0xF`) rather than
  decimal multiply/divide, so they correctly round-trip a seed value with
  the sign bit set - this dialect's only integer type is signed, and
  decimal division of a negative bit pattern is NOT the same operation as
  unsigned nibble extraction.
- **No ternary operator** (established during the KaesuGaesu port) — every
  `cond ? a : b` in this game (`text.c`'s draw-mode pick, `form.c`'s
  On/Off text and highlight-color picks, `boardScene.c`'s completed-lines
  status branch) became if/else.
- **`double` doesn't exist**, only `float` (established since pdxlander) —
  `updateSceneGameOver`'s `double endPct` became `float`.
- **`inline` has no established meaning here** — this compiler's own docs
  say `-O1`/`-O2`/`-O3` are accepted but ignored ("expect to hand-optimize
  hot paths"), and no prior port in this project has ever used `inline` -
  dropped the same way `static`/`const` are, on the "if in doubt, drop the
  qualifier" principle already established for those two.
- **`const` dropped throughout** (matches every other port).

## Real shim bugs found and fixed (not this game's fault)

Both found from direct user playtesting reports against the running port,
not from any probe or code review - a good reminder that "compiles and the
title/menu/gameplay screens look right" doesn't prove input or audio are
actually wired correctly end to end.

### 1. `getButtonState()`'s `pushed`/`released` broke on a second call within the same frame

**Report**: "input while playing does not seem to work (can't rotate or
move block)". Confirmed with a dedicated isolated probe (spawn an I-piece,
tap the A button repeatedly from a clean spawn with nothing else pressed,
screenshot after each tap) - the piece never rotated from horizontal to
vertical across 4 taps, while a HELD ArrowRight key clearly moved the piece
(via DAS auto-repeat).

**Root cause**: `shim/pd_impl.h`'s `pd_impl_getButtonState()` re-read raw
hardware AND advanced `g_pd_prevButtons` on *every single call*, not once
per real frame. `boardScene_update()` (faithfully ported from upstream,
unmodified in spirit) calls `SYS->getButtonState()` **twice** in one frame
- once at the top for DAS bookkeeping (`current` only), then again inside
`updateSceneDropping()` for the actual movement/rotation reads (`pushed`).
The FIRST call already advanced `g_pd_prevButtons` to match the currently-
held buttons; by the time the SECOND call ran (moments later, same frame),
`pushed = now & ~g_pd_prevButtons` computed against a `g_pd_prevButtons`
that had *already* been updated to `now` - so `pushed` came back empty on
that second call, every single frame, for every button. DAS-held movement
kept working because it only reads `current` (unaffected); a genuine
single-frame "was this JUST pressed" check (rotation, and any tap-only
non-DAS movement) could never fire. This is a real, general shim bug -
calling `getButtonState()` more than once per frame with `pushed`/
`released` requested is a legitimate, common pattern (this exact game does
it, faithfully matching its own real Playdate source), and real hardware's
documented contract is that every call within one frame returns the same
cached snapshot.

**Fix** (`shim/pd_impl.h`, `shim/pd_impl_all.h`, `shim/pd_impl_sysmenu.h`):
split the raw-read-and-advance step out into a new `pd_impl_latchButtonsForFrame()`,
called exactly once per real frame `pd_impl_runFrame_all()` allows the game
to run (before the button-callback poll and the update callback - its only
two consumers). `pd_impl_getButtonState()` itself is now a pure read of
that frame-latched snapshot, safely callable any number of times per frame
with identical results. `pd_impl_sysmenu.h`'s post-menu-close resync (which
used to call `pd_impl_getButtonState(NULL,NULL,NULL)` purely for its
prevButtons-advancing side effect) now calls `pd_impl_latchButtonsForFrame()`
directly, since that's the operation that actually has the side effect.

**Verification**: re-ran the same isolated rotate probe after the fix - the
I-piece cleanly alternated horizontal/vertical across repeated A taps.
Re-ran the fuller navigate+move+rotate+drop sequence too, all correct.
Regression-checked by recompiling every other game in this project
(kaesugaesu, stellarator, waternet, pdxlander, bullethell) clean against
the updated shim - none of their button-handling code calls
`getButtonState()` more than once per frame with `pushed`/`released`
requested (kaesugaesu's own `g_pd_suppressedButtons` mechanism, the other
consumer of this exact code path, was built and tested against a DIFFERENT
bug entirely and is unaffected by this change).

### 2. `sampleplayer->play()`'s `rate` parameter took a literal 0 as "zero speed" instead of "default rate"

**Report**: "the sounds for rotating, dropping blocks, making lines etc
don't play but music does play".

**Root cause**: real Playdate's documented convention for
`sampleplayer->play(player, repeat, rate)` is that a `rate` of `0` means
"use the normal/default rate (1.0)" - confirmed against this project's own
reference implementation, `Playdate_Api_SDL2/src/srcstub/pd_api_sound.cpp`'s
`pd_api_sound_playSamplePlayer`: `if (rate == 0.0f) rate = 1.0f;`, right at
the top before `rate` is used for anything. `shim/pd_impl_sound.h`'s
`pd_impl_snd_sampleplayer_play()` never had this special case - it took
`rate` completely literally and fed it straight into Vircon32's
`set_channel_speed()`, so a genuine `0` played the sample at zero speed:
functionally silent, frozen at its start position. Every sound-effect call
in `boardScene.c`'s `playSample()` (rotation/piece-settle/line-clear, all
faithfully ported from upstream) calls `SND->sampleplayer->play(samplePlayer,
1, 0)`, relying on exactly this real-hardware convenience - explaining
precisely the reported symptom, one call site, every SFX category at once.
Music was unaffected because `FilePlayer->play()` has no `rate` parameter
at all in the real API (rate is set separately via `setRate`), so it was
never exposed to this bug.

**Fix** (`shim/pd_impl_sound.h`): `pd_impl_snd_sampleplayer_play()` now
maps `rate == 0.0` to `1.0` before using it, matching the reference
implementation exactly. `setRate()` (a direct, explicit rate-setting call,
not `play()`'s convenience parameter) deliberately does NOT get the same
treatment - the SDL2 reference doesn't special-case it there either, a
caller that explicitly calls `setRate(0)` is presumably taken at its word.

**Verification**: grepped every other game in this project for
`sampleplayer->play(...)` call sites - every one of them (kaesugaesu,
stellarator) already passes an explicit `1.0`, never `0`, so this fix is
purely additive: it can only change behavior for a call that was
previously silent-by-accident, never for an existing working call.
Recompiled clean project-wide. Direct audio-output verification (does the
sample genuinely produce sound now) was not done via the Puppeteer
screenshot workflow used for the rest of this port, since it can't capture
audio - the fix's confidence comes from matching the reference
implementation's documented behavior exactly, the same standard this
project uses for interpreting the real API's contract elsewhere (see
CLAUDE.md's own repeated use of `Playdate_Api_SDL2` as the source of truth
for ambiguous real-API behavior).

### 3. "Game Over" text and form field labels invisible (black-on-black via a registered custom font)

**Reports**: "on the game over screen the text 'game over' is not
displayed", then, on the very next screenshot of the Options screen: "the
labels on this screen (new game) don't display either" - same underlying
bug, two separate call sites, found back to back.

**Root cause**: the SAME limitation already documented from the pdxlander
port (see its own README's "black-on-black HUD labels" entry) - a
REGISTERED custom font (this game's Public-Pixel atlas) always draws in its
own baked ink color, ignoring `setDrawMode`/the requested text color
entirely (`shim/pd_impl_text.h`'s custom-font draw path hardcodes an
identity/white multiply tint so the atlas's own real pixel content shows
through undistorted - by design, see that file's own header comment - but
that means it can never actually recolor text to white on request the way
the BIOS fallback font can). Two call sites requested white text over a
black background: `updateSceneGameOver` draws "Game"/"Over" with
`kTextColorWhite` over the GameOver screen's solid black fill, and
`form.c`'s `formDrawField` draws every field's label (`Seed`/`Level`/
`Music`/`SFX`) with `kTextColorWhite` above each box - the whole Options
screen has a black background (`optionsScene_init`'s `GFX->fillRect(...,
kColorBlack)`), so every one of those 4 labels was equally invisible.

**Fix** (`src/scenes/board/boardScene.c`, `src/form.c`): matches
`games/pdxlander`'s own already-established `draw_label` workaround for the
identical limitation - draw a small white background box behind the text
region (sized from `textWidth`/`textHeight`, not a fixed guess), then draw
the text in black (`kTextColorBlack`) instead of white, at both call sites.
Fully legible, same shim capability the rest of this game's text already
relies on (every field's VALUE text, and the GameOver/HUD text, already
drew black-on-white for the same underlying reason - only the two label-
class call sites had been left as white-on-dark).

**Verification**: triggered the GameOver state directly (via the fake
system menu's "End Game" item, Start → Down ×2 → A - much faster than
playing to a real top-out) and confirmed "Game Over" renders clearly, with
the Replay/New Game buttons underneath also correctly visible; separately
re-screenshotted the Options screen and confirmed all 4 field labels
("Seed"/"Level"/"Music"/"SFX") now render with a white background box and
black text.

## Asset pipeline

- **Images**: 14 individual PNGs (title/background/column/7 block
  textures/4 game-over frames), each registered as its own single-region
  texture via `pd_impl_gfx_registerBitmap()` - this game never uses
  `loadBitmapTable`, so no grid-table registration was needed anywhere.
- **Fonts**: the game's own real Public-Pixel `.fnt`-table PNGs
  (`Source/fonts/public-pixel/PublicPixel-Npt-table-N-N.png`, one real
  16-column glyph grid per point size, 8/9/10/11/12/14/16/18pt) are used
  directly - no build-time glyph-atlas-baking tool was needed for this
  port (unlike bullethell/pdxlander/stellarator, which each baked a NEW
  atlas from the real Playdate system font). Cropped each source PNG down
  to just the 6 rows (96 cells) actually needed for the 95 ASCII glyphs
  this game draws before baking - the 18pt table's full height (1152px)
  exceeds Vircon32's 1024px max texture dimension, so this was a real
  build-blocking constraint, not just a size optimization (`packrom`
  refused with "texture size is larger than allowed by Vircon32 GPU" until
  cropped). Per-glyph advance widths come from the game's own real `.fnt`
  metrics files via `tools/fnt_to_widths.py` (unmodified copy of the
  script `games/bullethell/tools/` introduced) - Public Pixel turns out to
  be perfectly monospace at every size (every glyph's width equals its
  point size), but the widths are still wired in as real per-glyph data
  rather than assumed uniform, since that's what the source `.fnt` data
  says.
- **Sounds**: all 4 real WAV files (3 short effects + the music track) are
  IMA ADPCM (format tag 17), same as `games/kaesugaesu/assets/sounds/`'s
  own real assets - `wav2vircon` accepts this format directly, no
  conversion tooling was needed (confirmed by precedent before assuming it
  would work).

## Build

```
cd games/playing-with-blocks
Make.bat
```

Produces `bin/playing-with-blocks.v32`. Same toolchain/workflow as every
other game in this project (see the root `CLAUDE.md`).
