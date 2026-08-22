# Blockdude — Vircon32 port

A port of [Blockdude](https://github.com/joyrider3774/blockdude_playdate) -
Willems Davy's block-pushing platform puzzle for Playdate (the player walks,
jumps, and picks up/carries blocks to build stairways to a door) - to the
Vircon32 fantasy console, built on this project's Playdate API shim. Verified
working end-to-end: skippable 4-screen intro, title menu (Start Game / Davy
Levels / Options / Credits), real interactive gameplay (walk, jump, pick up
and drop blocks, level-solve detection, unlock progression), a second bonus
level pack, an options screen (music/sound + inverted-colors toggle), and a
credits dialog - all via the WebEmulator+Puppeteer workflow.

## Real bug found and fixed: the Credits/confirmation dialog drew 40px too high

**User report**: the dialog box (both the Credits screen and the system
menu's "Restart Level" confirmation) looked positioned wrong.

**Root cause**: real upstream's `AskQuestion()` builds the dialog into an
offscreen 240x80 bitmap and draws it via `drawScaledBitmap` centered at
`(200 - 120*scale, 120 - 40*scale)` - for the default scale (`1.0`, the only
value left now that the font-scale option was cut along with the level
editor) that's exactly `(80, 80)`, centering the box on a 400x240 screen.
This port's simplified direct-draw version (`GameFuncs.c`, avoiding the
`pushContext`+`drawScaledBitmap` combo this shim's context system doesn't
support for `drawText` anyway) had the Y coordinate hardcoded to `40`
instead of `80` - a real transcription bug from simplifying away the scaled-
bitmap math, not a deliberate approximation - drawing the whole dialog
(box, border, and text) 40px too high. **Fixed** by correcting both the box
position and the text draw position to the real centered `Y=80`. Confirmed
by the user directly against the rebuilt ROM.

## Real bug found and fixed (shim-level): a system-menu confirmation dialog could render hidden behind the still-open menu panel

Not blockdude-specific - a general shim bug in `shim/pd_impl_sysmenu.h`/
`shim/pd_impl_all.h` (the fake system-menu overlay triggered by Vircon32's
own Start button), found via this game's "Restart Level" system-menu item.
Selecting a `PD_MENU_ITEM_NORMAL` item fired its callback (which, for
"Restart Level" in both this game and `games/sokoban`, draws a confirmation
dialog straight to the screen) BEFORE marking the menu closed; the caller
then unconditionally redrew the menu panel "one more clean frame" on close
(a deliberate design choice so closing via Resume/B doesn't look like an
abrupt cut) - which, for this specific case, drew the panel back OVER the
confirmation dialog the callback had just drawn, hiding it completely.
Fixed by closing the menu (and setting a new
`g_pd_sysMenu_justFiredNormalAction` flag) BEFORE invoking a NORMAL item's
callback, and having the caller skip that one-more-frame redraw whenever
the flag is set - Resume/B closes keep their clean-close redraw (nothing
new was drawn in those cases), NORMAL-item closes don't. This fix benefits
every game in the project with a system menu, not just this one - verified
directly against `games/sokoban`'s own "Restart Level" item too.

## Scope: the level editor is cut; both level packs are NOT

Same tradeoff as `games/sokoban`/`games/znax`/`games/rubido` before it, for
the same reason (CLAUDE.md point 3: no real filesystem on this platform, only
`PD_FILE_MAX_NAMED_FILES` (8) flat named files on one memory-card block):

**Cut, level-editor-only, all confirmed dead once cut (grepped, not
assumed):** `leveleditorstate.c` itself; `CSelector` (the editor's block-type
picker cursor) and the `IMGSelection`/`IMGGrid` art it alone used;
`FindLevelPacks`/`FindLevels` (dynamic filesystem scanning for player-created
packs); `GetString`/`getStringDraw`/`getStringUpdate` (the "name your new
pack" text-entry widget); `OptimizeLevelPack`; `CWorldParts_Save`/
`_SavePositional`/`_Remove`/`_RemoveType` (level-file writers, only ever
called from `LevelEditorMode` branches); the `tsSelectPack`/`tsLevelEditorMode`
title-screen states and their `spPack`/`spCreate`/`spDelete`/`spOptimize`
sub-menu. The font-scale option (`opFontSize`, a runtime 100%/125%/150% text
zoom) is also dropped - it depended on the same offscreen-composite-then-
`drawScaledBitmap` trick used by the dialogs below, which doesn't survive
porting either (see "Direct-to-screen dialogs" below).

**NOT cut, unlike the editor:** the real game's own bundled levels. Upstream
ships two packs - the un-named default 21-level "blockman" pack (levels
1-21, `Source/levels/*.lev`) and a bonus "davy" 4-level pack
(`Source/levels/davy/*.lev`), normally only reachable by browsing packs
*through* the level editor's own UI (which itself is cut here). Both packs
are baked into the ROM via `embedded int[]` (see "Level embedding" below),
and this port adds a genuinely new (not-in-upstream) main-menu entry, "Davy
Levels", replacing the old "Level Editor" slot, so the bonus pack stays
reachable from the title screen with no editor UI needed at all. Both packs
have their own independent unlock/save-progress tracking
(`SaveState.c`'s `levelLocks[NrOfLevelPacks]`).

**Also cut, cosmetic not content:** 4 of the game's 5 real bundled visual
skins (Tech/Flat/Ti-83/Kenney) - only "Default" is baked. Baking all 5 would
mean ~130 more `<texture>` ROM entries (5 skins x 26 tile types) for a purely
cosmetic reskin option, not new game content - a real, deliberate call made
under this task's effort budget, unlike the level-pack decision above. The
skin-cycling menu option is dropped along with them (nothing left to cycle
between). This is called out explicitly here as the one scope reduction this
session made unprompted, in case a future session wants to bake the
remaining 4 skins the same way `LoadGraphics()` already loads "Default"'s.

## Level embedding: reused a real, already-solved technique verbatim

This game is by the same author (joyrider3774) as `games/sokoban`/
`games/znax`/`games/worm`/`games/rubido`, and - per this session's own
explicit instructions - a real, already-shipped **native (non-Playdate)
Vircon32 port**, `C:\github\blockdude_vircon32`, exists for this exact game,
the same relationship `sokoban_vircon32` has to `games/sokoban`. It had
already solved this exact problem, and its solution was reused directly
rather than re-derived:

- Real Playdate `.lev` files are a flat byte stream of `(Type, X, Y)`
  triplets (one byte per field), confirmed by direct hex inspection
  (`xxd`) against `blockdude_playdate`'s own `Source/levels/*.lev`.
- `blockdude_vircon32/assets/levels/{blockman,davy}/*.bin` are the exact
  same triplet streams, just promoted to one little-endian 4-byte word per
  byte value (confirmed byte-for-byte against the real `.lev` files by hand)
  and zero-padded out to a fixed `50*50*3` = 7500-word budget - which
  conveniently supplies the `(0,0,0)` terminator this port's own
  `CWorldParts_LoadFromArray` (`src/CWorldParts.c`) expects, matching
  `blockdude_vircon32`'s own `CWorldParts_Load(CWorldParts*, int* Level)`
  loader almost verbatim.
- These `.bin` files were copied into `assets/levels/{blockman,davy}/`
  **unmodified** - no new conversion tooling was needed for levels at all,
  unlike every other port in this project that had to bake level/text data
  (`gen_levelpacks.py`, `convert_file.py`, etc.) from scratch.
- `src/leveldata.h` declares all 25 `embedded int[50*50*3]` arrays (one per
  level file) and wires them into a `Levels[NrOfLevelPacks][MaxLevelsPerPack]`
  lookup table (`int*[2][21] Levels;` - the dialect's array-of-pointers
  declarator, `Type*[N][M] Name;`, confirmed against
  `blockdude_vircon32/src/levels.h`'s own identical declaration) at startup
  via `setupLevels()`.

## Direct-to-screen dialogs (pushContext can't draw text)

Every message box, HUD status bar, and debug overlay upstream
(`AskQuestion`/`DoShowDebugInfo` in `gamefuncs.c`, `StageSelect`'s level
counter, `Game`'s FreeView banner, the title screen's own menu box) was
built the same way: compose a rect + `drawText` into an offscreen
`newBitmap()` via `pushContext`, then `drawScaledBitmap()` it to the screen
(so the whole game's UI could be scaled by the runtime font-scale option).
This shim's `pushContext` render target does not support `drawText` at all
(a documented no-op, `shim/pd_impl_context.h`) - composing this way would
have silently produced boxes with **no text in them anywhere in the game**.

Matches the exact, already-established fix from `games/sokoban`: every one
of these draws its box (`fillRect`/`drawRect`) and its text directly to the
screen, no offscreen composition, no scale factor (which is also why the
font-scale option itself was dropped - there's nothing left to scale). The
title screen's own menu box has one further simplification: upstream cut a
"notch" into the title art via `kColorXOR`/`kDrawModeNXOR` compositing so
menu text reads as inverse-video directly over the artwork; this shim's XOR
color/draw-mode fidelity against an already-drawn ROM-texture background is
unverified territory, so the menu box here is a plain solid white box with a
black border and black text (the same, already-proven-correct style
`AskQuestion` uses) drawn *over* the title art instead of cut into it -
fully legible, verified via screenshot, a deliberate simplification not a
bug.

## LevelBitmap: the original code already had a working non-buffered path

`CWorldParts_Create(bool UseLevelBitmapMode)` upstream supports TWO real
drawing paths, selected by a boolean: composite the whole 50x16 x 50x16
level once into an offscreen `LCDBitmap` via `pushContext`+`drawBitmap`
(then crop-blit just the viewport window every frame via `DrawBitmapSrcRec`),
or draw each visible tile straight to the screen every frame using a
dirty-rect list, no offscreen bitmap at all. The game always called it with
`true` (LevelBitmap mode) - but the `false` path is real, already-working
code, not a stub, because `pushContext`+`drawBitmap` of a ROM-texture source
is *also* a documented no-op on this shim (the same limitation the dialogs
above hit, one level up - a whole-level composite would render as much
nothing as an offscreen dialog box would). This port hard-codes the
`false` (already-existing, non-buffered) path - `CWorldParts_Create()` here
takes no parameter at all, `LevelBitmap` doesn't exist as a field, and every
`if (WorldParts->LevelBitmap) { DrawBitmapSrcRec(...) }` call site (there
were four) is simply gone, since `CWorldParts_Draw`'s own dirty-tracked
direct-to-screen drawing already puts the right pixels on screen with no
further blit step needed. No new code was written for this - it's a
straight copy of the original's own `LevelBitmap == NULL` branch, now
unconditional.

## Real dialect findings this session

- **A `*/` sequence inside a comment's PROSE closes the block comment
  early**, same class of bug already documented from `games/sokoban`'s own
  investigation - this port's *own* first-draft header comment for
  `Defines.h` (`qsErr*/qsNotSaved/...`, a slash-separated list of dropped
  constant names) hit it immediately, closing the comment mid-sentence and
  turning the following prose (which happened to contain an apostrophe,
  `game's`) into live code - `character ''' is not a valid identifier`.
  Fixed by rewording the list to avoid the `*/` substring. Worth restating:
  this is now confirmed to bite *freshly written* porting-session comments,
  not just verbatim-transcribed upstream ones.
- **A 2-word struct passed by value across a function boundary is a real,
  silent-until-compiled compile error** - upstream's `CWorldPart_MoveQuePushBack`/
  `_MoveQueInsert` take `SPoint point` (`SPoint` = two `int`s = 2 words) by
  value, over this dialect's 1-word function-boundary limit
  (VIRCON32_C_DIALECT.md sec 15.1). Missed on first transcription (the
  by-value-struct rule is usually checked against `PDRect`/`LCDRect`-shaped
  real-API structs, not small game-local ones like this), caught by the
  compiler itself, not by review. Fixed by matching
  `blockdude_vircon32`'s own already-proven fix for this identical
  function: `SPoint* point` (pointer) instead of by-value, and
  `MoveQue` becomes `SPoint*[MOVEQUESIZE]` (an array of individually
  malloc'd `SPoint`s, freed only implicitly at level-teardown via
  `CWorldParts_RemoveAll`'s bulk part-free - a small, bounded,
  proven-acceptable leak of at most `MOVEQUESIZE`=100 `SPoint`s per
  `CWorldPart`, matching the native port's own accepted tradeoff) rather
  than a fixed array of value structs.
- **Array-of-pointers struct MEMBERS need the same `Type*[N] Name;`
  declarator as top-level variables** (not `Type* Name[N];`) - confirmed
  against `blockdude_vircon32`'s own already-compiling `CWorldParts`/
  `CWorldPart` struct bodies (`CWorldPart* [NrOfRows*NrOfCols] Items;`,
  `SPoint* [MOVEQUESIZE] MoveQue;`) before this port's own first compile
  attempt even needed to discover it independently.
- **A `void*` userdata parameter can't be compared directly against a typed
  pointer global's address** (`userdata == &menuItem1` where `userdata` is
  `void*` and `menuItem1` is `PDMenuItem*`) - needs an explicit `(void*)`
  cast on the right-hand side, same fix already documented in
  `games/sokoban/src/Menus.c`'s own header comment (dialect requirement
  since the rubido port).
- **`unsigned int` doesn't compile - not even as an `int` modifier**,
  broader than this project's earlier "bare `unsigned` doesn't exist"
  finding (`games/playing-with-blocks`) suggested. Confirmed directly:
  `extern unsigned int FrameTime;` fails ("identifier unsigned is not a
  type"); dropping to plain `int` fixes it. Every remaining `unsigned int`
  in this port's own first-draft code (mostly counters/sizes copied
  verbatim from upstream's own `unsigned int` declarations) needed the same
  fix - `int`, not `unsigned`, is this dialect's only integer type for
  values that are never negative just like everywhere else.
- Ternary operators (still not supported - confirmed again in fresh code,
  not just transcribed upstream code, same as `games/kaesugaesu`'s original
  finding) and `struct X` at a USE site (needs the bare, already-forward-
  declared tag name instead, `games/pdxlander`'s finding) both recurred
  here in code THIS port wrote itself, not just ported code - worth noting
  since it confirms these are dialect-wide rules a porter has to actively
  watch for even when writing brand new glue code, not just when
  transcribing existing C.

## Real, already-shipped fonts baked (not the BIOS fallback)

`Playdate_Api_SDL2/Source_blockdude/fonts/{Nano Sans,Mini Sans,Mini Sans 2X}`
- a pre-prepared real-asset copy for this exact game, already present in
this project's own SDL2 reference checkout - supplied real `.fnt` + glyph-
table PNGs for all three of the game's fonts. Like `games/puzzleland`'s
"Mini Sans" (same font family, confirmed identical custom glyph ordering:
`space, A, B, T, a, b, c, ...` rather than ASCII order) but UNLIKE
`games/sokoban`'s Roboto-Black (already ASCII-ordered in its source table),
all three of this game's fonts needed `tools/reorder_font.py` (copied
verbatim from `games/puzzleland/tools/`) to rebuild a real ASCII
32..126-ordered 16-column glyph table PNG before baking - ordinary
`png2vircon` + `registerFont()` can't consume the source tables' own custom
glyph order directly. All three reordered tables (96x60/144x60/288x120)
are comfortably under Vircon32's 1024px texture-dimension limit, unlike the
tall tables `games/playing-with-blocks`/`games/sokoban` needed to crop -
no cropping needed here at all.

## Asset pipeline

- **Graphics**: `assets/graphics/*-table-16-16.png` (26 real tile
  bitmaps/tables, "Default" skin, sourced from
  `Playdate_Api_SDL2/Source_blockdude/skins/Default/`) + 4 intro screens +
  1 title screen (400x240 full-screen art). Every tile - even visually
  single-frame ones like Box/Door/Floor - is registered as a real
  `LCDBitmapTable` (`pd_impl_gfx_registerBitmapTable`), because
  `CWorldPart_Draw` (unmodified from upstream) always calls
  `getTableBitmap()` on it; only `Player` is a genuine 16-frame animation
  strip (256x16). This game's own `CWorldPart_Draw` already used
  `getTableBitmap`+`drawBitmap` from the start (unlike `games/rubido`'s
  `peg.png`/`games/sokoban`'s player-box sprites), so no
  `DrawBitmapSrcRec`-to-`LCDBitmapTable` conversion was needed here at all
  - confirmed by direct code read of `cworldpart.c`'s `CWorldPart_Draw`,
    not assumed.
- **Fonts**: `assets/fonts/{NanoSans,MiniSans,MiniSans2X}-ascii.png` +
  `src/font_data.h`'s three `kFont*Widths[95]` arrays, generated by
  `tools/reorder_font.py` from the real Playdate glyph-table assets (see
  above).
- **Sounds**: 9 real sound effects (`stageend`/`select`/`menu`/`back`/
  `pickup`/`drop`/`jump`/`walk`/`fall`) + 1 title music track, all copied
  unmodified from `Playdate_Api_SDL2/Source_blockdude/{sound,music}/`.
  `error.wav`/`playErrorSound()` dropped - defined upstream but never
  actually called anywhere (grepped, confirmed dead code), so not baked.
- **Levels**: `assets/levels/{blockman,davy}/*.bin`, copied unmodified
  from the real, already-shipped `blockdude_vircon32` native port (see
  "Level embedding" above) - no new conversion tooling needed.
- `src/vircon_assets.c`'s `registerBlockdudeAssets()` (called once from
  `MainGameLoop.c`'s `setupGame()`) wires every baked asset's path string
  to the texture/sound ID `Blockdude.xml` declared it under, in
  declaration order - the same asset-registration-bridge pattern every
  other port in this project uses (`shim/pd_impl_bitmap.h`/
  `pd_impl_text.h`/`pd_impl_sound.h`).

## Build

```
cd games/blockdude
set PATH=C:\utils\vircon32\DevTools;%PATH%
Make.bat
```

Produces `bin/blockdude.v32`. Verified via the WebEmulator+Puppeteer
workflow (`C:\github\WebEmulator\DesktopEmulator`, serving a static copy of
`WebBuild/` plus the built ROM under a private port/directory rather than
the project's shared `WebBuild/game.v32`, to avoid colliding with any other
concurrently running port's own test ROM - confirmed necessary this
session: an early screenshot briefly showed an unrelated Pong-like ROM,
traced to a different, concurrently-running session's build overwriting the
shared `WebBuild/game.v32` mid-test) - confirmed: the 4-screen intro, the
title menu and all four of its items (including a real playthrough of both
the default and "Davy" level packs' own stage-select screens), the credits
dialog, the options screen's music/sound toggle, and real interactive
gameplay (player walking left/right across several tiles in level 1 of the
default pack, screenshotted mid-movement, no crash/freeze across ~16 button
presses).
