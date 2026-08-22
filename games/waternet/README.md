# Waternet — Vircon32 port

A port of [waternet_playdate](https://github.com/joyrider3774/waternet_playdate)
(a pipe-rotation/sliding puzzle game) to this shim, built on real subsystems only
(graphics, ROM-baked bitmap tables, ROM-baked FilePlayer sound, memcard save
data, system menu items, BIOS text) — nothing this game touches needed a stub.

Verified working end-to-end: title screen → game-mode menu → actual puzzle
gameplay (level/moves counter, cursor, board rendering), via the
WebEmulator+Puppeteer workflow. See `screenshot_titlescreen.png`,
`screenshot_menu.png`, `screenshot_gameplay.png`.

## Building

`Make.bat` (run from this directory, with the Vircon32 DevTools on `PATH`)
does the full pipeline: `compile` → `assemble` → `png2vircon` (28 textures) →
`wav2vircon` (10 sounds) → `packrom`, producing `bin/waternet.v32`.

## Layout

- `main.c` — the single-TU amalgamation (`#include`s every `src/*.c`, no
  linker on this platform) plus `PlaydateAPI` wiring and the `main()` loop.
- `src/` — the original game source, copied from upstream with the edits
  below. `src/pd_api.h` is a one-line forwarding stub (nested quoted
  `#include`s resolve relative to the including file's own directory here,
  so every original `#include "pd_api.h"` just works).
- `src/vircon_assets.c` — **not** part of the original game. Bridges this
  port's build-time-baked textures/sounds to the exact path strings the
  unmodified game code passes to `loadBitmapTable`/`loadBitmap`/
  `loadSoundFile` — see `shim/pd_impl_bitmap.h`/`pd_impl_sound.h` for why
  this bridge exists on this platform at all.
- `assets/` — source PNGs (reflowed, see below) and WAVs, the real inputs to
  `png2vircon`/`wav2vircon`. `obj/` holds build output only.

## What had to change, and why

This is a real illustration of CLAUDE.md's stated architecture facts — this
game happened to need almost none of the by-value-struct/varargs rewriting
those facts warn about (no `PDRect`/`LCDRect` by-value usage anywhere in it,
only ~4 `%`-format `logToConsole`/`error` calls), but hit a long tail of
**dialect syntax differences** and **two real gaps in this shim** that
hadn't been exercised by any prior probe.

### Dialect syntax (mechanical, no behavior change)
- `unsigned` doesn't exist at all on this compiler (confirmed empirically,
  not from the dialect doc, which has two contradictory notes about it) —
  swept to plain `int` throughout (`unsigned int`/`unsigned char`/bare
  `unsigned`).
- Array declarations need `type[n] name`, not `type name[n]` — including
  2D arrays (`type[n][m] name`) and array-of-pointer locals
  (`char*[24] skinOptions`, not `const char* skinOptions[24]`).
- Multi-declarator lines with a repeated `*` per name
  (`PDMenuItem* a, * b, * c;`) don't parse — split into one declaration per
  line. (Plain comma lists without repeated stars, e.g. `int a, b, c;`, are
  fine.)
- No `f` suffix on float literals (`0.7f` → `0.7`), no `u` suffix on integer
  literals (`0xfu` → `0xf`).
- A bare `};` (stray semicolon after a function's closing brace, valid-but-
  unusual C) is a hard parse error here.
- `#include <x.h>` isn't supported (quoted-only); `stdint.h`/`stdio.h`/
  `stdlib.h`/`stdbool.h` don't exist as headers at all here (their contents
  are either built into the language — `bool`, `malloc`/`free`/`rand` live
  in `misc.h` — or simply weren't used: no `printf`, and the one `stdint.h`
  use was `uint32_t arg` in `eventHandler`, changed to plain `int`).
  `<time.h>` includes were dead (no POSIX `time()`/`clock()` calls anywhere)
  and just removed. `<string.h>` has a real equivalent — converted to
  `"string.h"` (Vircon32's own).
- Function pointers must be taken via explicit `&function`, never a bare
  function name — 4 call sites (`setUpdateCallback`, 3x
  `addOptionsMenuItem`) needed the `&` added.
- `const`-qualified pointers can't implicitly cast to this shim's (non-const)
  function-pointer parameter types — dropped `const` from a handful of
  path/outErr locals and function signatures that flow into
  `loadBitmap`/`loadBitmapTable`/`loadIntoPlayer` calls.
- No `memmove` in this platform's `string.h` (only the `strcpy`/`strcat`
  family) — `level.c`'s two shift-by-one-with-overlap call sites got a
  small hand-written `levelShift()` replacement (picks the safe copy
  direction based on which pointer is higher).
- **A real, silent miscompile**: `'\0'` isn't recognized as an escape by
  this lexer — it silently parses to the plain character `'0'` (value 48),
  not the null character (0). `printfuncs.c` used `'\0'` as an
  end-of-string SENTINEL in an array that also stores real `'0'` digit
  characters (also 48) — left as-is, this would have made any printed
  number containing a literal `0` digit stop rendering early, mistaking it
  for the terminator. Fixed by using the literal integer `0` as the
  sentinel (never collides with a real digit char) at all 4 call sites,
  confirmed by inspecting the actual emitted assembly, not guessed.

### Real shim gaps found (not this game's fault — fixed in `shim/`, benefit every future game)
- **`playdate->graphics->setDrawOffset` was declared in `pd_api_gfx.h`'s
  struct but never wired to any implementation** — a live NULL-pointer
  trap. This game calls it unconditionally in `eventHandler`. Fixed for
  real: added `pd_impl_gfx_setDrawOffset()` to `shim/pd_impl.h`, folded
  straight into the existing `PD_SCREEN_OFFSET_X`/`_Y` macros every
  primitive/bitmap/text draw call already routes its coordinate
  translation through, so the fix covers every existing draw call with no
  other code changes.
- **`playdate->sound->fileplayer->setStopOnUnderrun` was the same kind of
  gap** — declared, explicitly documented as "not wired" in
  `pd_impl_sound.h`'s own comment, but this game calls it for every
  `FilePlayer` it creates (6 sound effects). Fixed with a real (no-op, and
  correctly so — Vircon32 has no streaming audio to underrun in the first
  place, see that function's comment) implementation, wired for real.
- **`playdate->graphics->setDrawMode` was the same class of gap, found
  later** — after the game was already running end-to-end, pressing A
  repeatedly through a full Help-screen cycle (untested by the first pass)
  hung the CPU every time. Bisected by byte-hashing consecutive screenshots
  (confirming a genuinely stuck frame, not just a slow one) to `cursor.c`'s
  `drawCursors()`, which calls
  `pd->graphics->setDrawMode(kDrawModeBlackTransparent)` before drawing the
  cursor icon — declared in `pd_api_gfx.h`'s struct since the original
  full-ABI pass, never wired by any `pd_impl_*_init()` (only the unrelated
  *sprite*-level `setDrawMode` was ever wired). Worth noting why this one
  took longer to surface than `setDrawOffset`/`setStopOnUnderrun`: an
  uninitialized global function pointer here reads as address 0, a
  valid-looking address, not NULL — calling through it executes whatever
  data currently sits there as if it were code, so the outcome depends on
  unrelated program state at call time. Consistent with what was observed:
  the cursor icon rendered fine on earlier help screens and only hung on a
  later one, not "first call always crashes". Fixed with real state storage
  (returns the true previous mode, matching the real API's contract), but
  the mode is NOT actually applied to draws — ROM-texture bitmaps (the
  cursor icons included) have no CPU-readable pixels to recolor per-mode on
  this GPU; real per-mode tinting would need the same kind of foundation as
  `pd_impl_context.h`'s clip/stencil work, not attempted here. A systematic
  audit of all three subsystems this bug had now appeared in
  (`playdate_graphics`/`playdate_sprite`/`playdate_sound`) turned up 9 more
  unwired `playdate_graphics` fields and ~35 more unwired sprite/sound
  ones — none called anywhere in this game's source (confirmed by grep, not
  assumed), but **every one of them got wired anyway** rather than left as
  landmines for the next game - see CLAUDE.md's "Every declared API field
  now wired" entry for the full list of what's real vs. a documented no-op.
- **A real, load-bearing compiler limitation**, found by bisection, not
  guessed: a `switch` statement with ~25+ case labels, when reached through
  a function pointer stored via `setUpdateCallback` and actually driven by
  the per-frame update loop, reliably halts the CPU at runtime (confirmed
  "CPU halted" in the native emulator; a silent stuck-black-screen in the
  WebEmulator — no compile error, no assertion, nothing until it's
  actually run). Root cause not fully isolated — pinned down empirically
  via a long bisection (trimming `mainLoop`'s switch to 2 cases fixed it;
  an isolated switch of the same shape with trivial bodies, never wired
  through a callback, did NOT reproduce it standalone) to something about
  *large switches specifically reached through a stored/called function
  pointer*, not anything under application control. **Every switch
  statement over about a dozen cases in this game's source was rewritten
  to an if/else-if chain** (`mainLoop`'s 28-case gamestate dispatch,
  `rotateBlock`'s 49-case tile-rotation table, `setBlockTilesAsBackground`'s
  23-case skin dispatch, `printMessage`'s 12-case glyph-to-tile mapping) —
  same behavior, different C construct. Small switches (≤6 cases, several
  left throughout `titlescreen.c`/`level.c`) were left alone; no evidence
  they're affected, and rewriting every switch in the codebase
  "just in case" wasn't worth the diff size.
- **Music silently failed to resume after a title-screen round trip** —
  user-reported ("play → quickly back to title → play again → pause →
  resume" leaves music dead), confirmed correct on real hardware, so a
  port-specific bug, not this game's fault. Root cause:
  `pd_impl_snd_fileplayer_play()` used `play_sound()`'s auto-scan-for-a-
  free-channel on every call; under enough stop/play churn across this
  game's music player AND its six sound-effect FilePlayers all competing
  for Vircon32's 16-channel SPU pool, the scan could return a channel and
  report success while that channel never actually started playing. Fixed
  in the shim by having each player remember its last channel and reuse it
  directly via `play_sound_in_channel()` when confirmed free, falling back
  to the scan only when it isn't — see CLAUDE.md's "music silently failed
  to resume" entry (session 8) for the full investigation and fix writeup.

## Known simplifications (inherited from the shim's own documented scope, not new to this port)
- The "Inverted" color option is a real, saved, round-tripping setting, but
  has no visual effect — `playdate->display->setInverted` is a real,
  intentional no-op (see `shim/pd_impl_display.h`'s own comment for why a
  true implementation would mean baking a second, inverted copy of every
  block-tile texture).
- `setRefreshRate` is real and actually enforced (session 7, follow-up):
  `pd_impl_runFrame_all()` only runs the update callback (and everything
  downstream of it) at the requested rate - this game requests 15, so its
  own game logic genuinely runs 4x slower in wall-clock time than
  Vircon32's native 60Hz vsync, matching real hardware. See
  `pd_impl_display.h`'s header comment and CLAUDE.md's "setRefreshRate is
  now really enforced" entry for the implementation. One practical
  consequence worth knowing when testing any throttled game: anything timed
  in TICKS rather than wall-clock seconds (this game's intro splash screen
  included) now takes proportionally longer in real time to reach a given
  point - a wait time that was previously generous enough before this was
  enforced may no longer be.
- Looping music (`SelectMusic`/`playMusicFile`, called with `repeat=0` for
  every music track this game plays) now genuinely loops instead of playing
  once and stopping - a real bug in `shim/pd_impl_sound.h` found from a
  direct user report, fixed by reordering `set_sound_loop()` to run before
  `play_sound()` instead of after (the loop flag has to be set before
  playback starts, not applied retroactively). See CLAUDE.md's "looping
  FilePlayer/SamplePlayer music stopped after one cycle" entry.
- A real crash after a few minutes of ordinary idle gameplay (music
  playing, no button presses) was root-caused to an unbounded per-frame
  heap leak in `shim/pd_impl_bitmap.h`'s `getTableBitmap()` - this game's
  `cursor.c` calls it every single frame (regardless of input) and never
  frees the result, which is correct against the real Playdate API's own
  contract but leaked a fresh allocation per call under this shim's old
  implementation. Fixed by lazily caching one wrapper bitmap per table
  index instead of allocating one per call - verified via a 15-minute real
  idle-gameplay soak test (previously crashed at ~160s, now runs the full
  duration clean). See CLAUDE.md's "unbounded per-frame heap leak in
  getTableBitmap()" entry for the full root-cause writeup, including how
  the crash's debug-symbol-mapped instruction pointer confirmed it down to
  the exact source line.
- Save data goes to the shim's real memcard-backed multi-file store — untested
  against a real memory card in this port (the WebEmulator used for all the
  interactive verification here has no memory card support at all,
  per this project's own established findings); `pd_impl_file.h`'s
  `card_is_connected()` guards mean this degrades to "saves never persist,
  game still runs" rather than crashing, which is what was actually observed.
