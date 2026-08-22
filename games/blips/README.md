# Blips — Vircon32 port

A port of [Blips](https://github.com/joyrider3774/blips_playdate) (a
Sokoban-style puzzle game with exploding dynamite, special player-only boxes,
and dollar-coin collecting — a remake of the DOS Bips/Bips Gold/Bips Platinum
games by Bryant Brownell) to the Vircon32 fantasy console, built on this
project's shim (`../../shim/`). Real, previously-unmodified upstream C source
(~2,600 lines across `Blips`/`Common`/`CWorldPart(s)`/`CViewPort`/`Crank`/
`Sound`/`Pd_helperfuncs`/`GameFuncs`/`Menus`/`TitleScreen`/`StageSelect`/
`Game`/`Options`/`Instructions`/`Intro`/`Credits`), plus the real, unmodified
`.fnt`-derived Roboto-Black fonts and all 69 real bundled levels across all 4
real bundled level packs.

Verified working end-to-end via the WebEmulator+Puppeteer workflow (scripted
button input, not just static screenshots): the 3-screen skippable intro,
title menu (Play / pack-switcher / Options / Instructions / Credits — 5
items), cycling through all 4 level packs by name (Bips → Bips Gold → Bips
Gold (2P) → Bips Platinum), stage select, real gameplay in both a
single-player pack ("Bips") and a two-player pack ("Bips Gold (2P)", both
player sprites rendering and the active player moving correctly), Options
(Music/Sound toggles), Instructions (the real icon-legend screen, matching
the sprite art exactly), and Credits.

## This game is by the same author as `games/sokoban`/`games/znax` — and it showed

Per the task's own instruction, `C:\github\blips_vircon32` (a real,
already-shipped **native** Vircon32 port of this exact game, by the same
author, joyrider3774) was checked FIRST, before writing any conversion code.
It turned out to already have solved the two hardest problems in this port:

1. **The exact same tile-type-ID mapping.** `blips_playdate/src/Defines.h`
   and `blips_vircon32/src/Defines.h` both define `IDEmpty=1` through
   `IDExplosion=14` identically (confirmed by direct diff of the two files'
   `#define`s) — the same numeric ID means the same tile on both a
   Playdate-shim build and a from-scratch native build.
2. **Already-converted, already-shipped level data in a format this
   platform's `embedded` directive can bake directly.** `blips_vircon32/src/
   Levels.h` declares `embedded int[50*50*6] blipslevelN = "...\u32_levelN.lev";`
   for every level of all 4 real packs (26 + 9 + 9 + 25 = 69 levels) — a
   flat array of `(type, x, y)` triples, one per level part, padded with
   `(0,0,0)` sentinels out to `NrOfRows*NrOfCols` capacity. This is
   EXACTLY the byte-for-byte format `CWorldParts_Save_vircon()` (present,
   but unused, in the real upstream `blips_playdate` source itself) writes.

Since the ID mapping matches and the binary layout matches, this port
**copies the 69 real `.lev` files from `blips_vircon32/assets/levelpacks/`
directly** (`tools/` has no conversion script for this reason — there was
nothing to convert, only to copy) rather than re-deriving them by parsing
the real `.bip` text packs' own format at build time. `src/Levels.h` is
adapted directly from `blips_vircon32/src/Levels.h`'s own `embedded`
declarations and `Levels[pack][level]` table, and
`CWorldParts_LoadFromLevels()` (`src/CWorldParts.c`, replacing upstream's
`CWorldParts_LoadFromLevelPackFile`) is adapted directly from
`blips_vircon32/src/CWorldParts.h`'s own `CWorldParts_Load()` — the proven,
already-shipped reference for reading this exact binary layout. This
dramatically lowered the risk of this port compared to `games/sokoban`'s own
level-pack embedding work, which had to write a NEW Python conversion
script and hand-derive the format from `CLevelPackFile`'s text parser.

**All 4 real level packs are included, not reduced to one or a subset** —
per direct instruction, matching `games/sokoban`'s own precedent (whose
first draft over-reduced to one pack before being corrected). "Bips" (26
levels), "Bips Gold" (9 levels), "Bips Gold (2 Players)" (9 levels), and
"Bips Platinum" (25 levels) are all baked into the ROM and browsable by
name from the title screen, exactly like upstream's own dynamic pack list.

## Scope: the level editor is cut; level packs and metadata display are trimmed

Blips has the same architecture as `games/sokoban` in this respect: a full
in-game level editor (`LevelEditor.c`/`LevelEditorMenu.c`/`CSelector.c`/
`LevToBip.c`), `GetString`/`AskingGetString` (the editor's own on-screen
virtual keyboard for naming things), and a `SearchForLevelPacks()` that
scans a `levelpacks/` folder at startup for arbitrary user-installed `.bip`/
`.txt` files or per-level `.lev` override directories. All of this depends
on a real hierarchical, writable filesystem this platform genuinely does not
have (CLAUDE.md point 3) — cut entirely, matching the exact scope decision
already made and user-approved for `games/sokoban`. `CSelector.c` (used only
by the editor) and `LevToBip.c` (a `.lev`↔`.bip` format converter, used only
by the editor's own export feature) are cut along with it.

**One additional trim beyond sokoban's own precedent, specific to this
game's simpler level-pack format**: upstream's `CLevelPackFile` is a
runtime `.bip`-TEXT parser that also captures per-level `title`/`author`/
`comment` metadata (shown in a status bar under the level, and in the
Credits screen's "created by" line). Since this port loads levels directly
from the pre-converted BINARY `.lev` files (see above — the same files
`blips_vircon32` itself uses) rather than parsing `.bip` text at all, that
metadata does not exist to display — `blips_vircon32`, the native sibling
port that originated these exact level files, made the identical choice
(its own `StageSelect` shows no per-level title bar either). `StageSelect.c`
shows "Level Pack: `<name>` Level: X/Y" instead of a per-level title/author
line; `Credits.c` shows the real overall level authors (Bryant Brownell,
Landon Brownell, Caryn Brownell, The PocoMan Team — from the real upstream
`blips_vircon32` README, itself sourced from the original DOS games' own
credits) plus the selected pack's display name, rather than a per-pack
`author:` header lookup. `GameFuncs.c`'s `printTitleInfo()` (originally
showed "Levels by `<author>`" on every menu screen) is now a genuine no-op
for the same reason — the real authors are still shown, just once, on the
dedicated Credits screen instead of repeated everywhere.

## Real dialect findings this session

Mostly familiar territory (`typedef struct X X;`/pointer-multi-declarator/
no-`enum`/no-varargs/`0b`-binary-literal findings, all previously documented)
plus one new one:

- **Comparing a `void*` menu-item-callback `userdata` parameter against a
  typed pointer global's address directly (`userdata == &menuItem1`) fails**
  — needs an explicit `(void*)` cast on one side. This is the exact same
  finding already documented in `games/sokoban/src/Menus.c`'s own header
  comment; this port hit it fresh (independently, before checking sokoban's
  own fix) and confirms it's a real, repeatable dialect rule, not a one-off.
- Every other finding was already-known and applied directly: bare
  `typedef struct X X;`/`typedef struct X Y;` forward-declares → bare
  `struct X;` (CWorldPart.h/CWorldParts.h/CViewPort.h all had this, exactly
  like `games/rubido`/`games/pdxlander`); `CWorldPart *Player, *Player1,
  *Player2;`-style POINTER multi-declarators → one `Type* name;` line each
  (plain, non-pointer multi-declarators, e.g. `PDButtons currButtons,
  prevButtons;`, needed no change); no `enum` at all (`GameStates` was a
  tagged `enum` in the original `Common.h`) → plain `#define` int constants
  in `Defines.h`; no varargs (`pd->system->formatString`) → manual
  `strcpy`/`strcat`/`appendInt` (`itoa()`-based) throughout `Game.c`/
  `TitleScreen.c`/`Options.c`/`Credits.c`/`GameFuncs.c`; `0b10101010`-style
  binary literals (in the original `Pd_helperfuncs.c`'s now-dropped
  `kColorGrey` pattern) aren't supported at all — moot here since the whole
  dead fade-effect code that used it was cut (see below), same finding as
  `games/pdxlander`/`games/znax`.

## Dead-code cuts (grepped first, matching this project's own established methodology)

`Pd_helperfuncs.c`/`.h` shrank from ~375 lines to ~30: `drawTextColor`/
`clearDrawtextBitmapCache` (a `pushContext`+mask-bitmap colored-text cache —
confirmed by grep, NEVER called anywhere in this game, dead in the
ORIGINAL upstream source, not just broken on this shim), `startFade`/
`handleFade`/`pattern_set_*`/`bitmap_set_alpha*` (a checkerboard-dither
fade effect — also never called), and `logPower`/`pdDelay`/`FileExists`
(battery-logging / a busy-wait / the editor's file-existence-probing chain
— none reachable without the level editor's filesystem features) are all
gone. `DrawBitmapSrcRec`/`DrawBitmapScaledSrcRec` (the runtime sprite-strip
crop trick) WAS called — see the shim-fix section below for why it's gone
too. Only `drawText`/`loadFontAtPath`/`loadImageAtPath`/
`loadBitmapTableAtPath`/`setPDPtr` remain.

## Real shim-limitation fix: sprite-strip animation frames (same class as rubido/sokoban/znax)

`CWorldPart_Draw()` originally used `DrawBitmapSrcRec()` to crop one
`TileWidth`-wide frame out of a wider sprite-strip image
(`player.png`/`player2.png` — 16 frames each; `box.png` — 5 frames; `wall.png`
— 2 frames; `explosion.png` — 8 frames) via a runtime `pushContext`+
`setClipRect`+`setDrawOffset` trick. This shim's `drawBitmap`, for a
ROM-texture bitmap, only uses the clip rect as a bounding-box accept/reject
test before issuing ONE UNCLIPPED GPU blit of the bitmap's full extent — so
every animated part would have drawn its entire sprite strip, not just the
one selected frame (the same bug/fix class already found in `games/rubido`'s
`peg.png` and `games/sokoban`'s `player.png`/`box.png`). Fixed the same way:
all five images are registered as real `LCDBitmapTable`s
(`pd_impl_gfx_registerBitmapTable`, `src/vircon_assets.c`) instead of plain
bitmaps; `CWorldPart` gained a second `ImageTable` field, and
`CWorldPart_Draw` dispatches to `getTableBitmap`+`drawBitmap` for the five
animated types, keeping the plain `Image`+`drawBitmap` path unchanged for
the four genuinely single-frame types (Floor/Bomb/Diamond/Empty).

**One real upstream asset quirk found and fixed while registering these
tables**: `explosion.png` is 127px wide, not an exact `8 frames * 16px =
128px` multiple — a 1px-short upstream PNG-export artifact (confirmed by
direct pixel inspection: the 8th frame's content is intact, just missing
its last column of fully-transparent margin). `registerBitmapTable` needs
an evenly-divisible frame width, so the copy under `assets/graphics/
explosion.png` was padded with one transparent column before baking
(`tools/` has no script for this — a one-time, one-line PIL edit, not a
repeatable pipeline step, since the source asset won't change).

## Asset pipeline

- **10 single-region textures**: `background`/`titlescreen`/`instructions`/
  `intro1`/`intro2`/`intro3`/`floor`/`bomb`/`diamond`/`empty`
  (`registerBitmap`).
- **5 sprite-strip tables**: `player`(16)/`player2`(16)/`box`(5)/`wall`(2)/
  `explosion`(8) (`registerBitmapTable` — see the shim-fix section above).
- **3 fonts**: the real bundled Roboto-Black at 12/16/24pt — **reused
  byte-for-byte from `games/sokoban`'s own already-baked, already-cropped
  glyph-atlas PNGs and `font_data.h` glyph-width tables**, confirmed
  identical by direct pixel diff (`ImageChops.difference` → empty bounding
  box) against `blips_playdate/Source/fonts/Roboto-Black-*-table-WxH.png`
  cropped to the same region, and a byte-for-byte `diff` of the underlying
  `.fnt` metadata files against `Playdate_Api_SDL2/Source_blips/fonts/` —
  this is the exact same font family/point sizes bundled with both games.
  No new font-baking work was needed at all, just a copy.
- **9 sounds** (6 SFX + 2 more SFX (explode/collect, this game's own
  dynamite/coin sound effects) + 1 music track).
- **69 level files across 4 packs**: real binary `.lev` data, embedded via
  this dialect's `embedded` directive — copied directly from
  `blips_vircon32`, see above.

## Build

```
cd games/blips
Make.bat
```

Produces `bin/blips.v32`. Same toolchain/workflow as every other port in
this project (see the root `CLAUDE.md`).

## Verification

Verified via the WebEmulator+Puppeteer workflow — screenshots confirmed:
title menu (5 items, correct order), pack-switching through all 4 packs by
their display names, stage select's "Level Pack: X Level: Y/Z" bar, real
gameplay in a single-player level (player sprite visible and moving) and a
two-player level (both player sprites visible, active player moving),
Options (Music/Sound toggle display), the real Instructions screen (icon
legend matching the actual sprite art pixel-for-pixel), and Credits (real
author text, no per-level metadata as documented above).

**Operational note, worth remembering for any future session**: this
project's shared `WebEmulator/DesktopEmulator/WebBuild/` directory is a
contended resource — mid-session, `game.v32` there was overwritten TWICE by
what must have been other concurrent work in this environment (confirmed by
`md5sum`: the served file's hash changed between requests, and one
overwrite was even a completely different, unrelated game's ROM — briefly
producing a very confusing "Credits screen shows an unrelated game" false
alarm before the cause was found). Fixed by copying the WebEmulator's
static build output (`Vircon32Web.{html,js,wasm,data}`) plus this game's own
`.v32` into a private, session-local directory and serving THAT instead,
with an `md5sum` check immediately before and after each Puppeteer run to
positively confirm the served bytes matched the just-built ROM throughout.
Any future verification session on a game whose Puppeteer results look
inexplicably wrong (especially "shows completely unrelated content") should
suspect this shared-directory contention before assuming a real game bug —
verify the served ROM's hash matches the just-built one before spending
time debugging further.
