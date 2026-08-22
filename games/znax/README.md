# Znax — Vircon32 port

A port of [Znax](https://codeberg.org/joyrider3774/znax_playdate) (a falling-
blocks match/removal puzzle game for Playdate, inspired by the original
freeware Windows game by Nick Kouvaris) to the Vircon32 fantasy console,
built on this project's shim (`../../shim/`). Real, previously-unmodified
upstream C source (~1,300 lines across `znax`/`common`/`cworldparts`/
`cselector`/`cmainmenu`/`cgametypemenu`/`gamefuncs`/`sound`/
`Pd_helperfuncs`/9 `state_*` files).

Verified working end-to-end via the WebEmulator+Puppeteer workflow: the
two-screen intro ("Willems Soft Presents" / "A Game From Nick Kouvaris",
skippable with A/B), title screen (Play/Highscores/Credits menu), game-type
menu (Fixed/Relative timer), Ready/Go countdown into real gameplay (10x10
block grid, cursor movement, single/multi-block selection with the
select-animation, TIME/SCORE/LEFT status bar updating live), a full
Time-Over → high-score-name-entry (typing a name letter-by-letter with
wraparound, confirming, and the entry landing correctly in the saved table)
→ high-scores-list round trip, and the credits screen - all via scripted
button input, not just static screenshots.

## Dialect conversions

Standard, previously-established classes of change (see
`VIRCON32_C_DIALECT.md` and every other `games/*/README.md`):

- **`typedef struct X X;`-style opaque forward declares** (used throughout
  `defines.h`/`common.h`) - confirmed broken since the rubido port (`struct
  Name` on a typedef's right-hand side is a USE site, illegal under this
  dialect's "struct is a definition-only keyword" rule). Replaced with bare
  `struct Name;` forward declares, no typedef needed at all.
- **POINTER multi-declarators** (`extern LCDBitmap *IMG_timeover,
  *IMG_highscores, ...;` in `common.h`, `SamplePlayer *BlockSelectPlayer,
  *deletePlayer, ...;` in `sound.c`) → one `extern Type* name;`/`Type*
  name;` line each - a plain (non-pointer) multi-declarator needs no
  change at all (`extern PDButtons currButtons, prevButtons;` in
  `common.h` was left as-is), only a POINTER one fails outright.
- **Circular header `#include`s** (`common.h` would otherwise need
  `cworldparts.h`/`cselector.h`/`cgametypemenu.h`/`cmainmenu.h`, and vice
  versa) → dropped in favor of forward declares (`struct CWorldParts;` etc.
  in `common.h`) + amalgamation ordering, matching every other port.
- **`enum eFadeType {...};`** (tagged, in `Pd_helperfuncs.h`) → plain
  `#define fadeNone 0`/`fadeIn 1`/`fadeOut 2` int constants - no `enum`
  keyword at all on this dialect, even tagged (confirmed since the
  playing-with-blocks port).
- **`#pragma pack(push, 1)`/`#pragma pack(pop)`** (`defines.h`, packing
  `SaveData` to a specific byte layout) → dropped entirely. No `#pragma`
  support on this dialect at all, and no cross-platform save-file
  compatibility to preserve anyway - this is a brand-new, independent
  Vircon32 memory-card save, never read by real Playdate hardware or vice
  versa, so an ordinary unpacked struct layout is exactly as valid.
- **A macro DEFINITION using the ternary operator fails at the
  `#define` site itself, even if the macro is never invoked** - a genuinely
  new finding this session. `Pd_helperfuncs.h`'s `samplepixel`/`drawpixel`
  macros (`(... ) ? kColorWhite : kColorBlack`) hit `fatal error: character
  '?' is not a valid identifier start` during compilation despite being
  grepped-confirmed unused anywhere in this game's actual source - unlike a
  ternary used in ordinary code (rejected at the use site, an established
  finding since kaesugaesu), this dialect's preprocessor appears to
  tokenize/reject a macro body eagerly at definition time, not lazily at
  expansion time. Fixed by dropping the four affected macros
  (`samplepixel`/`setpixel`/`clearpixel`/`drawpixel`) entirely, since a
  macro body using a ternary can't be rewritten to if/else the way ordinary
  code can.
- **`uint8_t`/`uint16_t`/`uint32_t`/`long`/`long int`/`size_t` → `int`**,
  **`char Name[N]` → `int[N] Name`**, **`const char*`/`const int` →
  `int*`/`int`** throughout (no fixed-width, `long`, or `size_t` types on
  this platform; strings are plain int-arrays project-wide).
- **`pd->system->formatString(...)`** (doesn't exist on this platform at
  all) → Vircon32's real `itoa()` plus manual `strcpy`/`strcat` into fixed
  stack buffers, same pattern as every prior port. Four small helpers
  (`gamefuncs.h`/`.c`, NOT part of upstream) cover every width/padding
  format string this game actually uses: `formatZeroPad2`/`formatZeroPad3`
  (zero-padded N-digit, matching `"%02d"`/`"%03d"`), `formatSpacePad2`
  (space-padded right-aligned 2-digit, matching `"%2d"`), `formatZeroPad7`
  (matching `"%07ld"`, the high-score column). A plain `"%s"`-only format
  string (two spots - the timer-type label in `state_showhighscores.c`, the
  instructions line in `state_gethighscorename.c`) needed no helper at all,
  just the literal string passed directly.
- **`calcCRC(void *data, size_t len)` iterating BYTE-by-byte via a
  `uint8_t*`** (`gamefuncs.c`, checksumming `SaveData` for the memory-card
  save) → reinterpreted to iterate WORD-by-word via an `int*` instead,
  since Vircon32 is word-addressed (no true byte addressing at all). Safe
  and sufficient because the exact same algorithm is used for both saving
  and loading (self-consistent), and there's no cross-platform save-file
  compatibility to preserve (same reasoning as the dropped `#pragma pack`
  above).
- **`playdate->display->setOffset(...)` → `playdate->graphics->setDrawOffset(...)`**
  (`src/znax.c`'s `setupGame()`) - same substitution as every prior
  joyrider3774 port in this project (`display->setOffset` is a documented
  no-op on this shim; `graphics->setDrawOffset` is real and achieves the
  same visible intent, centering this game's 320-wide logical play area on
  the 400-wide Playdate screen). Confirmed visually centered.
- **The real Playdate system font, reused byte-for-byte** - `znax.c` calls
  `pd->graphics->loadFont("/System/Fonts/Roobert-10-Bold", &err)`
  unmodified. Rather than re-baking a new glyph atlas, this port reuses the
  EXACT already-baked Roobert-10-Bold texture + width table from
  `games/bullethell/src/font_data.h`/its glyph-strip PNG - same font, same
  registration parameters, just copied into this game's own
  `src/font_data.h`/`assets/fonts/`.

## `drawTextColor()` rewrite (same pattern as `games/worm`)

`Pd_helperfuncs.c`'s original `drawTextColor()` builds colored text by
rendering black text into a `pushContext`'d cache bitmap, masking it, and
compositing the masked result - but this shim's `pushContext` target
doesn't support `drawText` at all (a documented, deliberate no-op in
`shim/pd_impl_context.h`), so upstream's whole masking trick silently draws
nothing on this platform. Grepped every real call site in this game: all of
them request plain `kColorBlack` EXCEPT two spots in the high-score-name-
entry screen requesting `(LCDColor)kColorGrey` (a dithered "this row is
still being typed" visual cue). Since the real system font this game
already uses bakes real black ink, `drawTextColor()` was rewritten to just
call `drawText()` directly - the grey-pattern case is a deliberate,
documented simplification (drawn plain black too, a minor cosmetic loss,
not a functional one - the row's position and text content stay correct).
The entire 40-item text-bitmap render cache this function used to maintain
was dropped along with it, since it only ever existed to amortize the
(broken, on this shim) masking trick's cost.

## `(LCDColor)kColorGrey` needs an explicit `&kColorGrey[0]`

`kColorGrey` is a global `LCDPattern` (`int[16]`, an array type).
`state_gethighscorename.c`'s two calls casting it directly to `LCDColor`
(`(LCDColor)kColorGrey`) needed rewriting to `(LCDColor)&kColorGrey[0]` -
the same implicit-array-decay-then-cast-to-int limitation already
established since `games/pdxlander`/`games/worm` (an array expression can't
be cast to an integer type in one step on this dialect; take its address
explicitly first).

## Asset pipeline

- **21 images**: registered as single-region textures via
  `pd_impl_gfx_registerBitmap()`.
- **1 bitmap table** (`images/blocks`, 7 columns x 5 rows, 23x23 cells,
  35 frames = 5 block colors x 7 animation phases) - `CBlock_Draw`
  (`cworldparts.c`) already indexed it correctly via
  `getTableBitmap(IMG_blocks, Block->Color * 7 + Block->AnimPhase)` in the
  ORIGINAL upstream source, unlike `games/rubido`'s `peg.png` (which needed
  converting FROM a runtime-cropped single bitmap TO this same
  table-based pattern) - no fix needed here, this game already used the
  real, working mechanism from the start.
- **Font**: the real Playdate system font, `Roobert-10-Bold` - see above.
- **13 sounds + 1 music track**: all confirmed-working WAV formats
  (established by earlier ports).

## Build

```
cd games/znax
Make.bat
```

Produces `bin/znax.v32`. Same toolchain/workflow as every other game in
this project (see the root `CLAUDE.md`).
