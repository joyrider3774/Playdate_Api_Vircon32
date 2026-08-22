# Playdoban (Sokoban) — Vircon32 port

A port of [Playdoban](https://github.com/joyrider3774/sokoban_playdate) (a
Sokoban puzzle game for Playdate) to the Vircon32 fantasy console, built on
this project's shim (`../../shim/`). Real, previously-unmodified upstream C
source (~5,100 lines across `Sokoban`/`Common`/`GameFuncs`/`CWorldPart(s)`/
`CHistory`/`CSelector`/`CLevelPackFile`/`Crank`/`Sound`/`Pd_helperfuncs`/
`Menus`/`Titlescreen`/`Credits`/`StageSelect`/`Game`/`LevelEditor(Menu)`),
plus the real, unmodified `.fnt`/glyph-atlas font assets and all 18 real
bundled `.sok` level packs.

Verified working end-to-end via the WebEmulator+Puppeteer workflow: title
screen (real Roboto-Black font, not the BIOS fallback), browsing all 19
baked-in level packs left/right with correct per-pack author/title metadata
shown live, entering Stage Select, real gameplay (level rendering, player
movement, real per-glyph-proportional text), and the credits screen.

## Scope: the level editor is cut; level packs are NOT

The original game has a full in-game level editor (place/remove tiles, save
edited levels, create/delete/rename whole level packs) and a
`SearchForLevelPacks()` that scans a `levelpacks/` folder at startup for
arbitrary user-installed `.sok`/`.txt` files or `.lev`-per-level directories.
Both depend on a real hierarchical filesystem a player can write to and side-
load files onto - something Vircon32 genuinely does not have at all (CLAUDE.md
point 3: one fixed-size memory-card block, `PD_FILE_MAX_NAMED_FILES` (8)
flat named files, no directories, no way for an end user to add a file to
the console in the first place). **The level editor (`LevelEditor.c`/
`LevelEditorMenu.c`), `CSelector` (used only by the editor), and every
`LevelEditorMode`/`StageReload`/`GetString*`/`AskingGetString` code path are
cut entirely** - this was a direct, explicit scope decision (not a silent
omission), made after surfacing the tradeoff to the user before starting.

**Level packs themselves are NOT reduced to one** - per direct follow-up
instruction, all 18 real, unmodified upstream `.sok` files (`Source/
levelpacks/*.sok` - `696`, `Cosmonotes`, `Cosmopoly`, `Erim Sever
Collection`, `GRIGoRusha 2001/2002/Remodel Club/Special/Star/Sun`, `LOMA`,
`Microcosmos`, `Minicosmos`, `Myriocosmos`, `Nabokosmos`, `Picokosmos`,
`SokEvo`, `SokHard`, `SokWhole`) are baked into the ROM and browsable with
left/right on the title screen, exactly like upstream's own dynamic pack
list - just indexing into a fixed, build-time-known array instead of
scanning a directory. `pimpernel/` (a directory of individually-saved
binary `.lev` files in a completely different format - almost certainly a
local level-editor test artifact, not a real shipped pack) is deliberately
excluded, per direct instruction.

## The level-pack embedding technique (new to this project, real and general)

All 18 packs (~295KB of text, one pack over 69KB alone) are embedded via
this dialect's `embedded` global-array directive (`VIRCON32_C_DIALECT.md`
§16.4/§3): `embedded int[N] Name = "path\\to\\file.bin";` reads a file
**at compile time** into ROM (read-only cartridge space), not RAM - zero
heap cost for what would otherwise be a huge static or malloc'd blob.

The catch: the file must be exactly `N*4` bytes (one 4-byte little-endian
word per array element - `embedded int[N]` is genuinely an array of 32-bit
words, not raw bytes). `tools/gen_levelpacks.py` (new, NOT part of upstream)
converts each real `.sok` text file into that format - one word per source
character, plus one trailing zero word (the parser is NUL-terminated-string
style, `while(*pchar)`). **This technique, and the conversion script's
approach, is adapted directly from a real, already-shipped, already-working
prior solution to this exact problem**: `C:\github\sokoban_vircon32` (a
native, non-Playdate Vircon32 Sokoban port by the same author, solving the
identical "bake real Sokoban level-pack text into ROM" problem) - its own
`assets/convert_file.py` uses the exact same one-word-per-character
approach, confirmed correct by that project's own working ROM. Worth
remembering for any future port needing to embed large read-only text/data:
`embedded` + a small preprocessing script is the right tool, not a giant
literal `int[]` initializer in a header (which this port's own first draft
tried before this was found - works, but bloats compile time and, unlike
`embedded`, still costs real RAM at runtime).

`CLevelPackFile`'s `MAXLEVELS` was reduced from upstream's `2250` to `700` -
`696.sok` (the largest pack) has 694 levels, so 700 keeps real headroom
without loss of any actual content; `2250` was sized for arbitrary,
unbounded future user packs that can no longer be added at all, and would
make this one struct alone need ~12.7MB - more than Vircon32's ~8MB malloc
heap has room for. This tradeoff (RAM budget vs. matching upstream's literal
constant) was surfaced to the user directly before deciding, since it's a
real judgment call, not a mechanical port choice.

Level-pack unlock progress (`UnlockedLevelsPerPack[19]`) persists as ONE
shared save file (`"unlockdata.dat"`, holding the array plus the last-
selected pack index) rather than upstream's one-file-per-pack-by-name -
`PD_FILE_MAX_NAMED_FILES` (8) doesn't come close to fitting 19 separate
save files.

## Real dialect findings this session

- **A macro-body `*/` sequence closes the enclosing block comment even when
  it's clearly meant as prose, not code** - `Common.h`'s own header comment
  originally read `...GetString*/AskingGetString...` (a `*` immediately
  followed by `/`, purely coincidental from listing two symbol names
  separated by `/`), which silently ended the `/* ... */` comment right
  there, turning the REST of the file into live code - the actual compile
  error surfaced many lines later, on an unrelated backtick, making the
  real cause non-obvious until the file was grepped for stray `*/`
  sequences. Worth remembering: any comment listing symbols with `/`
  between them needs a space guarding against an adjacent `*`.
- **`strstr`/`strchr` don't exist in this dialect's real `string.h`** -
  confirmed against the actual headers (`C:\utils\vircon32\DevTools\
  include\string.h`): only `strlen`/`strcmp`/`strncmp`/`strcpy`/`strncpy`/
  `strcat`/`strncat`/`itoa`/`ftoa` are provided. `CLevelPackFile.c` (which
  upstream leans on both for) needed hand-rolled implementations - adapted
  directly from the same real, working fix in `sokoban_vircon32`'s own
  `CLevelPackFile.h`.
- **`SomeStruct* field = 0;` (bare integer zero, not `NULL`) fails** -
  `"cannot assign int to const-qualified struct X*"` - `CWorldPart.c`'s
  `Result->ParentList = 0;` needed to become `= NULL;`. The error message's
  "const-qualified" framing is misleading (nothing here was declared
  `const`); the real issue is this dialect not accepting an implicit
  int-to-pointer conversion for a bare `0`, unlike real C's classic
  "any 0 is a null pointer constant" leniency.

## Real shim fix: `CWorldPart`'s Player/Box sprite-strip animation

`CWorldPart_Draw()` used `DrawBitmapSrcRec()` to crop one 16x16 frame out of
`player.png` (a 256x16, 16-frame strip - 4 directions x 4 walk frames) /
`box.png` (a 32x16, 2-frame strip - on/off a spot) - the same runtime
`pushContext`+`setClipRect`+`setDrawOffset` crop trick already found broken
during the rubido port (this shim's `drawBitmap`, for a ROM-texture bitmap,
only bounding-box-tests the clip rect before issuing ONE UNCLIPPED GPU blit
of the bitmap's full extent). Fixed the same way rubido's `peg.png` and
znax's (already-correct) `blocks.png` were: `player.png`/`box.png` are
registered as real `LCDBitmapTable`s (16 and 2 frames) instead of plain
bitmaps, and `CWorldPart` gained a second `ImageTable` field (`Type ==
IDPlayer`/`IDBox` use `getTableBitmap`+`drawBitmap`; every other type -
Floor/Wall/Spot/Empty, all genuinely single-frame - keeps using the plain
`Image`+`drawBitmap` path unchanged, since a single-frame image never needed
cropping in the first place, even under the old broken behavior).

## Real bug found and fixed: a genuine stack-buffer overflow, matching a user-reported crash

**User report**: selecting a locked (not-yet-unlocked) level in Stage Select
shows the confirmation dialog, then the CPU halts.

**Root cause, found by code review** (not by reproducing the crash - the
user explicitly asked for a code-level diagnosis instead): `StageSelect.c`'s
local `Tekst` buffer was declared `int[100]`, but the "level not unlocked"
message (`"This Level Hasn't been unlocked yet!\n...\n\nPress (A) to Play
(B) to Cancel"` plus two up-to-3-digit level numbers) is 121 characters -
`strcpy`/`strcat`/`appendInt` all write straight past the end of an
undersized destination on this dialect (no bounds checking at all), so this
is a real 21-word stack buffer overflow on EVERY attempt to select a locked
level, corrupting adjacent stack memory (very plausibly the return address,
matching the reported "CPU halted" crash signature exactly). A second,
latent overflow existed in the same buffer for a level's title+author line
(up to 129 characters in the worst case: `MAXTITLELEN` 50 + `MAXAUTHORLEN`
75 + separator). **Fixed** by enlarging `Tekst` to `300`, matching the
generous headroom every other message buffer in this game already uses
(`Game.c`'s `Msg` is 500, `GameFuncs.c`'s `printTitleInfo` buffer is 250).

## Real bundled fonts, not the BIOS fallback

The game's three real fonts (`Roboto-Black` at 12/16/24 point) are baked as
real glyph atlases, not left to the shim's BIOS-font fallback. The glyph-
strip PNGs and per-glyph advance-width data both come from
`Playdate_Api_SDL2/Source_sokoban/fonts/` (the real Playdate `.fnt` files -
confirmed to be a plain UTF-8 text `<char><TAB><width>` format by direct
inspection, not Panic's proprietary binary glyph format). Only the first 6
rows (96 cells ≥ 95 ASCII glyphs actually used) of each table are baked -
the 16pt/24pt tables' full height (1100px/1595px) exceeds Vircon32's 1024px
max texture dimension outright, the same real, build-blocking constraint
already documented for `games/playing-with-blocks`' own font.

## Asset pipeline

- **8 images**: 6 single-region textures (`registerBitmap`) + 2 sprite-strip
  tables (`registerBitmapTable`, see the `CWorldPart` fix above).
- **3 fonts**: real glyph atlases, see above.
- **10 sounds** (6 SFX + 4 music tracks).
- **19 level packs**: embedded ROM data, see above - `tools/
  gen_levelpacks.py` regenerates `assets/levelpacks/*.bin` from the real
  upstream `.sok` files if ever needed again (they won't change).

## Build

```
cd games/sokoban
Make.bat
```

Produces `bin/sokoban.v32`. Same toolchain/workflow as every other game in
this project (see the root `CLAUDE.md`).
