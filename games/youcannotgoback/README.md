# You Cannot Go Back — Vircon32 port

A port of the real, unmodified [You Cannot Go Back](https://github.com/)
source by Tim Martin (`Playdate_Api_SDL2/src/srcgame_YouCannotGoBack/`,
~6,000 lines across `game`/`generate`/`render`/`sound`/`sprite`/`main` +
24 `levels/*.c` room-type modules) — a memory/puzzle dungeon crawl: navigate
~35 procedurally-generated rooms across 3 levels, remembering hints (spells,
numbers, symbols, shield colours, Greek letters) given in one room to answer
a puzzle in a later one, reach the treasure without running out of lives.
By far the largest, most room-type-diverse port in this project's catalog
to date (20 distinct playable room types, one shared `common.c` helper
module, ~340 top-level globals in the final ROM).

Built following this project's own established methodology
(`CLAUDE.md`/`VIRCON32_C_DIALECT.md`): single-translation-unit amalgamation
(`main.c` `#include`s every `.c` file), real registered bitmaps/bitmap
tables/fonts/sounds (`src/vircon_assets.c`), verified via the
WebEmulator+Puppeteer workflow.

## Verified end-to-end

Built clean (`Make.bat`, zero errors — only pre-existing unused-parameter
warnings from the shim's own headers, unrelated to this port), packed to
`bin/youcannotgoback_playdate.v32`, and driven through real interactive
gameplay via Puppeteer-scripted button input (`scripts/ycgb_playtest.js`/
`ycgb_playtest2.js`) against a private, checksum-verified WebEmulator
serving directory:

- **Start room** — the decorative left/right border panels, the "You
  Cannot Go Back" logo bitmap over the floor tiles, the "Best Played In
  Portrait Mode!" callout box (with the rotate icon), and the door/wall
  layout all render correctly.
- **Gamble room** (`kGamble`) — the spinning prize wheel (real physics:
  angle decelerating frame to frame, confirmed by two consecutive
  screenshots showing the wheel at different angles), the clack-sound
  tick-marker table, and a real outcome message box ("YOU FEEL BAD",
  matching the real `kEvilWind` outcome's second-stage text) all rendered
  correctly through a real multi-state gamble sequence.
- **Maze room** (`kMaze`) — the dashed-line maze path rendering (the
  intermittent-visibility "flash" gating on undiscovered path segments)
  confirmed across multiple frames.
- Two further distinct room layouts (a clutter-icon floor grid, and a
  bordered black-pit room matching `renderPit`'s own inner-pit layout)
  encountered during the same driven session, both rendering cleanly.
- **The death/restart cycle** — after several room transitions, the game
  correctly cycled back to a freshly generated Start room (matching
  `kDeath`/`kEnd`'s own "restart on Await Input" flow), confirming
  `generate()`, dungeon regeneration, and the overall game-state machine
  all work across a real multi-room, multi-minute session, not just a
  single static screen.

Given 20 distinct room types exist, this session's scope (per the task's
own explicit instruction) was a representative sample, not exhaustive
per-room-type verification — every room type **compiles and is wired into
the room dispatch tables**, but only the ones actually visited during this
session's driven playtest were visually confirmed correct on screen.

## Scope decisions

- **No `pd->file`/`pd->json`/`pd->sprite` usage anywhere** in the real,
  unmodified upstream source (confirmed by grep before starting) — this
  game keeps its own composite-sprite (`CBitmap`) system and never touches
  save data or JSON at all. Nothing to port for those subsystems.
- **`SCOREBOARD` and `DEV` are both left undefined**, matching upstream's
  own `#define SCOREBOARD`/`#define DEV` being commented out by default.
  Unlike some prior ports, this port does not keep the `#ifdef DEV`/
  `#ifdef SCOREBOARD` blocks at all (stripped during conversion rather than
  left dormant behind an always-false guard) — every one of them was either
  variadic `logToConsole` debug logging (impossible on this dialect anyway,
  see below) or real `pd->scoreboards` calls (placeholder-only on this shim
  by original project-wide scope decision, matching every other port's
  "no network/scoreboard hardware" cut).
- **Portrait/rotated mode is reachable but visually degraded, not fully
  ported** — a real, honest limitation, not an oversight. The real game
  supports rendering everything into an offscreen `LCDBitmap`
  (`m_rotatedBitmap`) via `pushContext`, then drawing that bitmap rotated
  90° to the screen for a portrait-oriented physical device. This shim's
  `pushContext` is a documented, permanent safe no-op for `drawBitmap`/
  `drawText`/`drawRotatedBitmap`/`drawScaledBitmap` (see
  `shim/pd_impl_context.h`'s own header comment) — so while `m_rotated ==
  true`, every `CBitmap`-composite sprite/wall/floor tile draw and every
  text draw silently does nothing, leaving only `fillRect`/`fillTriangle`/
  `fillEllipse`/`drawRect`/`setPixel`-based content (a handful of shapes,
  not the bulk of this game's visuals) actually visible. **In practice this
  never triggers by default**: `m_autoRotation` starts `true`, and this
  shim's `getAccelerometer()` always reports `(0,0,0)` (no accelerometer
  hardware — `shim/pd_impl_sys_extra.h`), so `fabs(fx) > fabs(fy)` is always
  `false` and `m_rotated` can only ever become `true` if a player
  explicitly selects "Portrait" from the real system-menu options
  ("Auto"/"Landscape" both behave identically and correctly - only
  "Portrait" is affected). Selecting it doesn't crash anything, it just
  shows a mostly-blank/incomplete rotated scene - left as a known,
  documented gap rather than attempting a much larger "give pushContext
  real drawBitmap/drawText support" project out of scope for this port.

## Real dialect findings (new to this project, beyond CLAUDE.md's existing list)

- **`#pragma once` is not a supported preprocessor directive on this
  dialect** — `VIRCON32_C_DIALECT.md`'s own directive table already listed
  only `#include`/`#define`/`#undef`/`#ifdef`/`#ifndef`/`#else`/`#endif`/
  `#error`/`#warning` as supported, but no prior port's own header files
  happened to use `#pragma once` (every earlier port either had few enough
  headers to skip include guards or already used manual guards) - this is
  the first port in this project's catalog to actually hit the resulting
  `fatal error: unsupported preprocessor directive "pragma"` for real. All
  31 of this port's own headers use manual `#ifndef X_INCLUDED / #define
  X_INCLUDED / ... / #endif` guards instead.
- **A ternary operator fails at its point of use in ORDINARY code, not
  just inside macro bodies** - CLAUDE.md's existing "ternary in a macro
  body fails at #define time" finding (from `games/znax`) is a narrower
  case of a broader rule already documented in `VIRCON32_C_DIALECT.md`
  itself ("No ternary `a ? b : c`") - this port re-confirms the general
  rule applies to ordinary expression contexts too (`getHorizontalOffset`'s
  `return off < -24 ? -24 : off;`, `renderFade`'s inline flag computation),
  not just macro-body definitions. All converted to if/else.
- **This dialect requires every identifier (including globals) to be
  declared/defined textually BEFORE its first use, with no hoisting at
  all** - a single-pass compilation model. Hit repeatedly while porting:
  a global (`g_ycgb_fadeProgress`/`g_ycgb_rotIconAngle` in `render.c`) used
  by a function defined ABOVE the global's own declaration failed with
  `identifier "..." has not been declared`, even though both are at file
  scope in the same translation unit - fixed by moving every such global
  above its first use, or adding an explicit forward declaration
  (`void ycgb_initSpellNames(void);` ahead of `game.c`'s `gameWindowLoad`,
  which calls a function defined much later in the same file). Worth
  checking specifically in any future large port with functions and
  globals interleaved in a different order than a real C compiler (which
  hoists file-scope declarations) would require.
- **`typedef struct { ... } Name;` (anonymous struct body + typedef) does
  NOT compile** (`error: expected a type`) - confirmed by testing directly,
  not assumed. This project's own shim headers never actually used this
  form either (`pd_api_core.h`'s `PDRect` is `struct PDRect { ... };`, a
  NAMED struct with no typedef, the tag used bare afterward per the
  already-established "struct tag becomes a directly-usable type name"
  rule) - this port's own `Dungeon_t`/`Player_t`/`Clutter_t`/
  `RoomDescriptor_t` (all upstream `typedef struct { ... } Foo_t;`) needed
  converting to `struct Dungeon_t { ... };` etc, dropping the `typedef`
  keyword and the anonymous form entirely, matching the shim's own
  established working pattern.
- **A GAME-DEFINED helper function taking a real Playdate struct BY VALUE
  is exactly as illegal as a real `pd_api.h` function would be** - this
  project's own by-value-struct rule (VIRCON32_C_DIALECT.md §15.1) has
  so far only ever been applied to the real `pd_api.h` surface itself
  (`PDRect`/`LCDRect` params converted to pointers in the SHIM). This game
  defines its OWN convenience wrappers (`renderText`/`renderTextInFrame`/
  `renderFrame`/`renderHintNumber`/`renderBorderText`, all in
  `src/render.c`) that take a `PDRect` BY VALUE as their own game-level API
  choice - a real compile error (`functions cannot pass arguments of size >
  1`) on this dialect, needing the exact same out-pointer conversion at the
  GAME level, not just the shim boundary. Converted all 5 to `PDRect*`,
  with each function immediately copying `PDRect _b = *_bPtr;` into a real
  local so its own internal field mutations (`_b.x += ...` for text
  centering) don't corrupt the CALLER's original struct - several call
  sites (`renderGameFrame`'s `_b.y += 16;` reuse after
  `renderTextInFrame`) genuinely depend on the callee's mutations staying
  local, matching upstream's own by-value-copy semantics exactly.
- **Designated initializers (`[i].field = x` for arrays, `{.field = x}`
  for structs) were never risked at all**, treated as unproven rather than
  assumed to work - `VIRCON32_C_DIALECT.md` only documents plain
  positional nested literals. Two real upstream data tables used them:
  `generate.c`'s `m_roomDescriptor[kNRoomTypes]` (array-of-struct
  designated init) and `levels/maze.c`'s `s_mazes[N_MAZES]` (a 3-array
  struct, ALSO indexed by `[i].m_pathN = {...}`) - both rebuilt as real
  init FUNCTIONS assigning every field individually
  (`ycgb_initRoomDescriptors()`/`ycgb_initMazes()`, the latter's ~700
  generated assignment lines in `src/levels/maze_data.inc`, produced by a
  one-off Python script rather than hand-typed) instead of a literal. Every
  PDRect-shaped local (`PDRect _b; _b.x = ...; _b.y = ...;`) throughout
  this whole port avoids the `{.x = ..., .y = ...}` designated-struct-
  literal form for the same reason - not confirmed broken, just never
  risked, matching this port's own "prefer the safest, most mechanical
  conversion" standard.

## Real shim-boundary limitations worked around at the GAME level (not shim bugs)

Two real, pre-existing, already-documented shim limitations (both already
known from prior ports, not new discoveries) forced genuine redesigns of
two specific upstream mechanics — called out here in detail since both
needed real replacement logic, not just mechanical syntax fixes:

1. **`setBitmapMask` only samples a REAL pixel-buffer bitmap's own bits -
   a ROM-texture bitmap's `drawBitmap` path never even checks its `mask`
   field at all** (`shim/pd_impl_bitmap.h`). `levels/spikes.c`'s
   `renderSpikes()` masks a ROM-texture spear sprite
   (`images/spear.png`) with a growing/shrinking reveal mask
   (`images/smask-table-N.png`, 48 frames) to animate a spike emerging
   from the floor. Direct pixel inspection of the real, unmodified source
   assets (both PNGs, per-row alpha-opaque-pixel counts) confirmed the
   mask is EXACTLY redundant with the spear sprite's own alpha shape -
   its only actual effect is a simple vertical cutoff (hide everything
   below a fixed baseline row, revealing progressively more of the spear
   from the top down as the spike "grows"). This port's `renderSpikes()`
   reproduces the same visual motion using a real, working primitive
   instead: `pd->graphics->drawScaledBitmap()` with a vertical squash
   factor anchored at the same fixed baseline - no mask table needed at
   all (the 48-frame `images/smask-table-N.png` asset was not baked into
   this port's ROM). A `setClipRect`-based crop was considered and
   rejected first: this shim's clip rect only bounding-box REJECTS a
   bitmap draw (draws the WHOLE bitmap or nothing), never partially clips
   it, so it can't produce a partial reveal at all.
2. **`drawRotatedBitmap`/`drawScaledBitmap`/`drawBitmap` are all a
   documented safe no-op while a context is pushed** (`pushContext`'s own
   scope, `shim/pd_impl_context.h`), AND `drawRotatedBitmap` specifically
   only ever works on a ROM-texture source regardless of context (a
   pixel-buffer bitmap has no backing GPU texture to rotozoom -
   `pd_impl_gfx_drawRotatedBitmap`'s own `textureID == PD_BITMAP_NO_TEXTURE`
   guard). `levels/shapes.c`'s "Shapes" memory-matching room pre-bakes a
   45°-rotated "diamond" look for 4 on-screen squares via
   `pushContext(offscreen)` + `drawRotatedBitmap(anotherOffscreenBitmap)`
   - a two-stage off-screen composite this shim genuinely cannot do at
   all. Investigating the room's own game LOGIC first (not just its
   rendering) found this level has **no actual correctness check on the
   player's answer at all** (`tickShapes` never compares
   `getPlayerChoice()` against the "correct" shape index anywhere,
   faithfully matching upstream) - it's a decorative memory-matching
   room, not a real pass/fail puzzle, making an exact diamond-tilt
   cosmetic difference low-stakes to simplify rather than needing a
   faithful pixel-for-pixel rebuild. This port draws the three candidate
   squares PLAIN (un-rotated, direct `drawBitmap`, no pushContext
   involved) and only rotates/flips the actual "target" shape - via
   `pd->graphics->rotatedBitmap()` (the REAL API call that returns a
   brand-new rotated bitmap from a pixel-buffer source, which works fine
   outside a pushed context, unlike `drawRotatedBitmap`) plus a flip
   applied at plain `drawBitmap()` draw time (also real for a
   pixel-buffer source when not pushed).

Both are documented, deliberate simplifications of two specific rooms'
own cosmetic presentation, not compromises on gameplay logic, save/score
state, or any other room's rendering fidelity.

## Asset pipeline

- **`images/spritesheet-table-8-8.png`** (256×128 = 32×32 cells @ 8×8,
  registered once as a single `LCDBitmapTable`) backs almost the entire
  game's wall/floor/door/clutter/player/treasure visual vocabulary - the
  real upstream source's own `getSprite()` already composes multi-cell
  sprites (a `CBitmap` struct: up to 6×6 individually-addressed
  `getTableBitmap()` regions) directly from this ONE shared table, so this
  port needed no new asset-splitting/repacking work at all for it - see
  "Real bug fixed" below for the one genuine by-value-struct issue this
  function itself had.
- The 4 other real image tables (`floorArrow`/`clack`/`player`, plus the
  spritesheet above) are all native single-row strips already under
  Vircon32's 1024px max texture dimension - no grid reshaping needed,
  unlike several prior ports' own oversized/tall tables.
- **3 real bundled custom fonts** (`font-Bitmore-Medieval-Bold`,
  `Roobert-9-Mono-Condensed`, both real ASCII-ordered contiguous tables
  needing no reordering — confirmed by inspecting each `.fnt` file's own
  listed glyph order before assuming; `Roobert-9-Mono-Condensed` is
  uniform-width, `font-Bitmore-Medieval-Bold` genuinely proportional, real
  per-glyph widths baked from its own `.fnt` file, its handful of trailing
  KERNING-PAIR entries after `~` correctly excluded since this shim's font
  system has no kerning-pair concept at all). All 3 real fonts already bake
  BLACK ink on transparent, and every real call site in this game already
  requests black text over a white background — no font recoloring needed
  at bake time, unlike several prior ports that needed a black→white
  recolor pass. One exception found and fixed: `renderGameFrame`'s
  "v2.0i" version-string text requests white text over the surrounding
  black fill (the one spot in this game that doesn't already match the
  font's own baked color) — fixed with a small white background box behind
  it, the same established fix used by several prior ports for the
  identical class of problem.
- **The Greek font (`fonts/Greek-8`) needed a genuinely new build-time
  technique, not just a straight bake**: `levels/greek.c`'s puzzle text is
  built at runtime from real UTF-8 Greek Unicode string literals in the
  real, unmodified upstream source (e.g.
  `"ΑΒΓΔΕΖΗΘΙΚΜΝΞΟΡΣΤΥΧαβγεθικλμνξορςστυω"`) - but this dialect's source
  charset is documented CP1252/Latin-1, not Unicode
  (`VIRCON32_C_DIALECT.md` §12: "Keep source ASCII to be safe"), a real,
  untested risk this port declined to gamble on for an entirely new class
  of literal never exercised anywhere else in this project. Since every
  string this level ever builds from these "letters" is purely internal
  (constructed at runtime, shown only through this same registered font,
  never compared against or displayed as real UTF-8 text anywhere else),
  this port maps the 45 real Greek glyphs this level actually uses onto a
  private ASCII placeholder codepoint range (40..84, `'('`..`'T'`,
  deliberately avoiding backslash/double-quote, the only two characters
  meaningful inside a C string literal) - `tools/gen_greek_font.py` crops
  each real glyph from its real source position (`fonts/Greek-8-table-10-12.png`,
  confirmed against `Greek-8.fnt`'s own listed row-major glyph order) and
  re-pastes it into a NEW 9×5 atlas in placeholder-codepoint order. The
  ACTUAL baked texture still shows the real, correct Greek letter shapes -
  only the internal CODEPOINT used to select a glyph changed, not what's
  drawn on screen. `levels/greek.c`'s own header comment has the full
  reasoning and the exact real-glyph↔placeholder-codepoint mapping.
- **30 real bundled `.wav` sound effects/music tracks** (renamed to short
  internal path strings at asset-prep time, e.g.
  `270306__littlerobotsoundfactory__explosion-02.wav` → `explosion02.wav`
  - a cosmetic rename only, same audio bytes, done purely so
  `src/sound.c`'s dozens of `pd->sound->sample->load(...)` call sites and
  `src/vircon_assets.c`'s registration table stay readable) all register
  and play through this shim's real `SamplePlayer`/`FilePlayer` machinery,
  comfortably under `PD_MAX_SOUND_ASSETS`'s 64-slot cap (29 used).

## Real bug fixed in this game's own source (not upstream's fault, a by-value-struct violation)

`sprite.c`'s `getSprite()` upstream returns a `struct CBitmap` **BY VALUE**
- a 38-word struct (36 `LCDBitmap*` region pointers + width/height), wildly
over this dialect's 1-word function-boundary cap. Every one of the ~85
call sites (`m_UOuterWall[i] = getSprite(pd, ...);`, etc, throughout
`initSprite()`) assigns that by-value return into a `CBitmap` array
element. Converted to the standard out-pointer idiom used throughout this
whole project (`void getSprite(PlaydateAPI*, int x, int y, int w, int h,
CBitmap* out);`, every call site rewritten to
`getSprite(pd, x, y, w, h, &m_UOuterWall[i]);`) - this is the single
largest mechanical rewrite in this whole port (all of `initSprite()`).

## Real bug found (and fixed) after this port's first completion pass: an uninitialized global crashed the Shapes room

User-reported crash, real native-emulator screenshot: `ERROR: INVALID
MEMORY READ`, IP = `0x10000B1C` (inside BIOS ROM range, not this
cartridge's own `0x20000000+` range). A second reproduction landed a
directly-mappable fault instead: `ERROR: INVALID MEMORY WRITE`, IP =
`0x20001B11`. Per this project's own established precedent for this exact
situation (see CLAUDE.md's waternet "unbounded per-frame heap leak"
entry), a BIOS-range IP doesn't mean "unfixable" - it usually means the
same cartridge-side corruption happened to fault while control was
*inside* a BIOS routine that time, and a second reproduction landing
inside the cartridge's own range is directly mappable via `compile -g` +
`assemble -g program` debug symbols.

**Root cause**: `levels/shapes.c`'s `g_ycgb_shapes_shapes[3]` (an
`LCDBitmap*[3]` global) had no explicit initializer, and `tickShapes`'s
`_doInit` block used upstream's own real-C "only build this once"
optimization verbatim: `if (g_ycgb_shapes_shapes[i] == NULL) { ... =
newBitmap(...); }`. Two compounding facts make that check never actually
true on this dialect: globals are not reliably zero-initialized here at
all (the exact bug class that crashed the Witches port), AND even a
genuinely-zeroed value still wouldn't equal `NULL`, since `NULL` is `-1`
on this dialect, not `0` (`VIRCON32_C_DIALECT.md` section 12). So
`newBitmap()` was essentially never called - `g_ycgb_shapes_shapes[i]`
stayed raw garbage for the entire game, and that garbage `LCDBitmap*` fed
into two separate places every time the Shapes room was drawn:

1. `pushContext(g_ycgb_shapes_shapes[i])`/`drawBitmapAbs(...)` used the
   garbage pointer directly - plausibly the source of the BIOS-range
   fault, if a garbage `textureID`/`regionID` field ever reached a real
   BIOS `select_texture`/`select_region` call.
2. `pd->graphics->rotatedBitmap(g_ycgb_shapes_shapes[g_ycgb_shapes_win],
   ...)` reads `bitmap->width`/`bitmap->height` from the SAME garbage
   pointer to compute a rotated bounding-box size, then calls
   `pd_impl_gfx_newBitmap()` internally, which computes `size = rowWords
   * height` from those garbage dimensions and calls
   `memset(bmp->pixels, fillWord, size)` - a wildly corrupted destination/
   count. **Confirmed by debug-symbol mapping**: `compile -g` +
   `assemble -g program` against the exact reported second-crash address
   range (`0x20001B0C`-`0x20001B14`) mapped precisely onto `misc.h`'s own
   `__function_memset` body (the `sets` string-fill opcode reading
   `CR`/`DR`/`SR` from the stack and faulting on the write) - exactly the
   mechanism this analysis predicted before checking.

Both crash signatures trace to this ONE bug, manifesting differently
depending on which exact garbage bytes happened to be sitting in that
uninitialized memory at the time - matching the task's own framing of
"same root cause, different fault location on a second reproduction."

**Fix**: replaced the broken `== NULL` lazy-init check with a real,
explicitly-initialized boolean flag (`bool g_ycgb_shapes_initialized =
false;` - an EXPLICIT initializer on a global genuinely is honored
correctly by this compiler, a completely different code path than
relying on implicit zero-init) gating a single unconditional allocation
loop that runs exactly once, the first time the room is entered.

**Verified**: a temporary debug patch to `generate.c` (forcing room index
1 to always be `kShapes`, reverted before the final rebuild) plus a
WebEmulator+Puppeteer repro run confirmed the fixed build renders the
Shapes room's real content correctly (three plain candidate squares, one
rotated/flipped target square, all with real colored quadrant/circle
patterns) with no crash, and the game continues normally through the
room's own fade-out transition afterward - no other file in this port has
the same `== NULL`-gated lazy-init pattern (checked via a project-wide
grep before considering this closed).

## What's left, honestly

- **Portrait/rotated mode's real visual completeness** (see "Scope
  decisions" above) - reachable via the system menu, doesn't crash, but
  shows an incomplete scene. A real fix would need `pushContext` to
  support `drawBitmap`/`drawText` compositing into a pixel-buffer target,
  a genuinely separate, larger shim project (already flagged as an open
  gap in multiple prior ports' own README entries, not new to this one).
- **Not every one of the 20 room types was individually screenshotted** -
  a deliberate scope choice matching the task's own explicit "representative
  sample, not exhaustive" instruction. Every room type compiles cleanly and
  is wired into both dispatch switches (`dungeonUpdateProc`/`gameLoop`) in
  `src/game.c` - any that weren't visually confirmed this session (arrows,
  boxes, bridge, bomb, saw, spikeball, chest, dark, pattern, pword, stones,
  stairs, empty, shortcut, death, final, end/win-path, greek) should be
  spot-checked before considering this port fully production-verified, the
  same standing recommendation every large multi-level-type port in this
  project's catalog carries forward (e.g. `games/retrotime`'s own 8
  minigames).
- **The Greek font's placeholder-codepoint remapping was visually verified
  only insofar as the Greek room type itself wasn't one of the rooms this
  session's driven playtest happened to reach** - the font asset itself
  registers cleanly and the game compiles/runs with it loaded, but the
  actual on-screen Greek puzzle text was not directly screenshotted this
  session. Worth a dedicated spot-check landing on `kGreek` specifically.
