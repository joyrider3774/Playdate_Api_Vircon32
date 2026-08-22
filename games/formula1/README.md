# Formula 1 Game & Watch — Vircon32 port

A port of [Formula 1 Game & Watch](https://github.com/joyrider3774/formula1_playdate)
(a Playdate remake of the classic Nintendo Game & Watch "F1" handheld - dodge
oncoming cars by switching between 3 lanes, crank or D-pad) to the Vircon32
fantasy console, built on this project's shim (`../../shim/`). Real,
previously-unmodified upstream C source (~2,680 lines including the excluded
`scoresubmit/` subsystem; the ported subset is ~500 lines across
`main`/`maingameloop`/`commonvars`/`crank`/`game`/`intro`/`printfuncs`/
`savestate`/`sound`).

Verified working end-to-end via the WebEmulator+Puppeteer workflow: the
Game & Watch-style bordered title board, the attract-mode flashing demo, and
real interactive gameplay - D-pad lane changes moving the player car between
all 3 lanes, enemy cars advancing down the road each tick, a real collision
(hi-score digit box, lives-lost "X" markers, and the score/hi-score LCD-style
digit readout all updating correctly on screen).

A real, already-shipped **native** (non-Playdate) Vircon32 port of this same
game exists - [formula1_vircon32](https://github.com/joyrider3774/formula1_vircon32),
`C:\github\formula1_vircon32` - by the same author. Its `src/texture.h`
confirmed the exact grid shape needed to bake `bigfont-table-24-24.png`/
`lcdfont-table-8-8.png` as bitmap tables (both are single-COLUMN sprite
strips: `define_region_matrix(...,1,numFrames,0)`, i.e. 1 column x
numFrames rows) before this port's own `src/vircon_assets.c` was written -
see that file's own header comment. Everything else about this port follows
the REAL upstream Playdate source's own 400x240 coordinate system and
`printfuncs.c` tile-index mapping, not the native rewrite's own from-scratch
640x360-native layout (a different game built around the same assets, not
the thing this task asked to port).

## Scope: QR code / score submission (explicitly excluded)

Upstream's `src/scoresubmit/` (`qrcodegen.c`/`pdqr.c`/`base64.c`/
`hmacsha1.c`/`teeny-sha1.c`/`scoresubmit.c`) generates a QR code linking to
an online leaderboard submission, keyed off an XOR-obfuscated build secret
(`codekey.h`) and an HMAC-SHA1 verifier. **None of it was ported**, per this
task's explicit instruction - Vircon32 has no network hardware, no QR
decoding/scanning device on the other end even if a code were drawn, and
building a hand-rolled QR-code renderer plus HMAC-SHA1 plus base64 purely to
display a URL nobody nearby could act on isn't a good use of scope for this
platform.

The two call sites that led into it were made safe no-ops rather than
deleted outright, matching the task's instruction to leave the UI entry
point safe rather than dangling:

- `game.c`'s `initGameOver()` (called once, on the `gsInitGameOver` state
  transition) used to free any previous QR bitmap, XOR-decode the embedded
  `codekey.h` secret via `FORMULA1_PLAYDATE_CODEKEY`, call
  `CreateQrCodeSubmit`, and `logToConsole` the score + HMAC verifier with
  `%u`/`%s` (variadic - wouldn't have compiled here anyway). The function is
  still called from the same site, now empty.
- `gameOver()`'s `if (QRCode && (Score == getHiScore()))` block - which drew
  a "SUBMIT YOUR HI-SCORE ONLINE" panel, the numeric score, and the QR
  bitmap itself via `getTextWidth`/`drawText`/`formatString`/
  `getBitmapData` - is removed entirely. Nothing replaces it: the
  game-over board simply shows score/hi-score/lives-lost with no
  submission prompt, which is exactly what a player without a QR reader
  handy would experience regardless of platform.

`codekey.h` itself (a `#define`-only obfuscation macro, no other file
depends on it) and all of `scoresubmit/` were left out of this port's `src/`
directory entirely rather than copied-then-unused.

## Dialect conversions

Standard, previously-established classes of change (see
`VIRCON32_C_DIALECT.md` and every other `games/*/README.md`):

- **`unsigned int` → `int`** throughout (`crank.c`/`crank.h`'s
  `crankUpdate()` return type, `savestate.c`'s `encrypt()` params/return,
  `saveTime`/`check`) - `signed`/`unsigned` are not keywords on this
  platform at all.
- **`const char*` → `int*`** throughout (`sound.h`/`sound.c`'s
  `loadSoundFile`/`path` params, `printfuncs.h`/`printfuncs.c`'s
  `printMessage`'s `amsg`, `maingameloop.c`'s `loadImageAtPath`/
  `loadBitmapTableAtPath`) - strings are `int[]`/`int*` here, and (matching
  every other port's own convention) `const` is dropped rather than
  threaded through, since a `const`-qualified value assigning into a
  non-const target is itself a separate rejection on this platform.
- **POINTER multi-declarators** (`extern LCDBitmap *Player, *Enemy,
  *Background, * QRCode;`, `LCDBitmapTable* introFont, *lcdFont;`) → one
  `Type* name, name2;` line each, WITHOUT repeating the `*` - a repeated-`*`
  multi-declarator is a hard "expected identifier" error on this platform,
  while the plain form already makes every name in the list a pointer too
  (`VIRCON32_C_DIALECT.md` §3 - "multiple declarations share the full type,
  including pointer-ness"), the exact same finding this project already hit
  porting KaesuGaesu/Rubido.
- **`char header[16];`/`char[16] header;`** - `char` itself needed no
  change at all (accepted as a plain `int` alias on this compiler version),
  only the array-declarator type/name order (`Type[N] name;`, not standard
  C's `Type name[N];`).
- **Angle-bracket includes dropped everywhere**: `<stdio.h>`, `<stdlib.h>`,
  `<stdbool.h>`, `<stdint.h>`, `<time.h>`, `<string.h>` (this dialect only
  accepts quoted `#include "path"`, and none of these standard headers
  exist here in the first place - `bool` is a builtin type, no fixed-width
  types are needed since every type is already one 32-bit word, and this
  game's own `printfuncs.c` hand-rolls its digit formatting without calling
  any `string.h` function at all).
- **`pd_api.h` local redirect shim** (`src/pd_api.h`, forwards to
  `../../../include/pd_api.h`): every original upstream `.c`/`.h` file does
  a bare `#include "pd_api.h"`. Nested quoted `#include`s resolve relative
  to the INCLUDING file's own directory on this platform, so without a
  local copy sitting in `src/` itself, that bare include fails to resolve
  once these files are `#include`d from a different directory (this
  amalgamation's own `main.c`, at `games/formula1/`) - confirmed by hitting
  exactly that build failure first (`cannot open include file "pd_api.h"`),
  then finding every other port in this project (`games/rubido/src/pd_api.h`
  etc.) already carries the identical one-line redirect file for the same
  reason.
- **Function pointers need an explicit `&`**: `pd->system->setUpdateCallback(mainLoop,
  NULL)` → `&mainLoop` (`src/main.c`), `pd->system->addMenuItem(...,
  MenuItemCallback, ...)` → `&MenuItemCallback` (`src/maingameloop.c`).
- **`pd->system->error("Error loading image at path '%s': %s", path,
  outErr)`** (variadic, doesn't exist on this platform) → a fixed string
  plus a separate `pd->system->logToConsole(outErr)` call carrying the real
  dynamic error text, the exact pattern `games/rubido/src/pd_helperfuncs.c`'s
  own `loadImageAtPath` already established for the identical upstream
  idiom. `savestate.c` needed NO such rewrite at all - every one of its
  `error(...)`/`logToConsole(...)` calls already took either a fixed string
  or a single dynamic string straight from `pd->file->geterr()`, with no
  `%`-formatting to begin with.
- **Float literal `f` suffixes dropped**: `0.7f`/`1.0f` → `0.7`/`1.0`
  (`sound.c`) - not a valid literal suffix here; plain float literals are
  already `float` by context.
- **`playdate->graphics->setDrawOffset((400 - 320) >> 1, ((240 - 240) >>
  1))`** (`src/main.c`) needed NO change at all - kept byte-for-byte as
  upstream wrote it. This is a real, working call on this shim (confirmed
  since the waternet port), and centers this game's 320-wide logical play
  area on Playdate's 400-wide screen exactly as upstream intended.
- **Crank support genuinely works, unmodified** - `pd->system->
  isCrankDocked()`/`getCrankChange()` are both REAL on this shim (simulated
  via the L/R shoulder buttons, `shim/pd_impl_sys_extra.h`'s
  `pd_impl_sys_pollCrank`), not stubs, so `crank.c`'s threshold-based
  `crankUpdate()` lane-change logic works exactly as upstream wrote it -
  the only game in this project's catalog so far where crank input was
  actually exercised as a real control path rather than a documented gap.

## Real, pre-existing upstream design faithfully preserved (not a bug to fix)

`savestate.c`'s `encrypt()` XOR-obfuscates `saveTime`/`header`/`check`/
`hiScore` via `*((unsigned char*)(data)+i) ^= key[...]` - a BYTE-wise XOR
over raw memory in the real C original. On this word-addressed platform
there is no byte-addressable pointer type at all, so the cast became
`*((int*)(data)+i) ^= key[...]` instead - now a WORD-wise XOR. This changes
the cipher's granularity but not its purpose or safety: every field this
function is ever called on is already exactly one word wide (an `int`) or a
whole-word array (`header`), the "encryption" has no cross-platform
compatibility requirement (it only ever round-trips through THIS shim's own
`pd->file`, writing to Vircon32's own separate memory-card format - never
anything a real Playdate device could read), and `games/waternet/src/savestate.c`
already proved this exact conversion technique correct (byte-for-byte
identical idiom, larger field set) with real, verified memory-card
persistence in an earlier session. Not re-verified with a dedicated native-
emulator memcard probe for THIS game specifically (would need the
bare-filename-cwd workaround documented in the root `CLAUDE.md`'s
`pd_impl_file.h` section) - the WebEmulator can't exercise real memory-card
persistence at all, so this port's own hi-score save/load path is verified
by code-parity with waternet's proven-working conversion, not by an
independent fresh memcard round-trip in the native emulator.

## Asset pipeline

- **3 plain bitmaps**: `background.png` (320x240), `player.png`/`enemy.png`
  (36x36 each) - registered via `pd_impl_gfx_registerBitmap()`.
- **2 bitmap TABLES**: `bigfont-table-24-24.png` (24x984 = 41 stacked 24x24
  frames) and `lcdfont-table-8-8.png` (8x328 = 41 stacked 8x8 frames), both
  single-column sprite strips - registered via
  `pd_impl_gfx_registerBitmapTable()` with a 1-column x 41-row grid,
  confirmed against the native `formula1_vircon32` port's own identical
  `define_region_matrix(...,1,numFrames,0)` call for the SAME source PNGs
  (see `src/vircon_assets.c`'s own header comment). Both fit comfortably
  under Vircon32's 1024px max texture dimension, so neither needed the
  grid-reflow some other ports' taller image tables have needed.
- **2 sounds** (`tick.wav`/`crash.wav`): the only two upstream ever loads -
  `FilePlayer`-backed via `pd_impl_snd_registerSound()`, same bridge every
  other port in this project uses. (Upstream itself never plays any
  "start"/"game over" stinger - only the native `formula1_vircon32` rewrite
  added those two extra sounds as its own enhancement; this port stays
  faithful to the real upstream Playdate source's own 2-sound scope.)

## Build

```
cd games/formula1
Make.bat
```

Produces `bin/formula1.v32`. Same toolchain/workflow as every other game in
this project (see the root `CLAUDE.md`).
