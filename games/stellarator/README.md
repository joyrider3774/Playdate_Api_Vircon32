# Bifusion (Stellarator) — Vircon32 port

A port of [Playdate-Stellarator](https://github.com/HegodiGames/Playdate-Stellarator)
("Bifusion" — Puzzle Bobble/Bust-a-Move meets 2048) to this project's Playdate API
shim for the Vircon32 fantasy console. Small game (~1,800 lines across 7 files),
and — unlike [waternet](../waternet/) or [bullethell](../bullethell/) — the *only*
real architectural wrinkle it exercises that neither of those did is **runtime
procedural audio synthesis**, which has no possible implementation on this
hardware at all (see below). Everything else compiled and ran correctly on the
first real build.

![Menu](screenshot_menu.png)
![Gameplay](screenshot_gameplay.png)
![Pause](screenshot_pause.png)
![Scoreboard](screenshot_scoreboard.png)

## Building

```
Make.bat
```
compiles `main.c` (the single-translation-unit amalgamation of the shim +
`src/*.c`), bakes 29 textures (28 images + 1 font glyph-strip) and 11 sounds,
and packs `bin/stellarator.v32`. Needs `compile.exe`/`assemble.exe`/
`png2vircon.exe`/`wav2vircon.exe`/`packrom.exe` on `PATH` (see the top-level
CLAUDE.md for where these live).

`tools/gen_sounds.py assets/sounds` regenerates the 11 baked WAV files from
their note-data tables (see "Procedural audio" below) — already run once,
output committed, only needs re-running if the note tables themselves change.

## Layout

- `src/` — the ported game source (`game.c/h`, `stage.c/h`, `ball.h`, `utils.c/h`,
  `main.c`), `pd_api.h` (forwarding stub to the shim), `vircon_assets.c` (asset
  registration bridge), `font_data.h` (generated glyph widths).
- `assets/images/` — the 28 stock PNGs (unmodified), plus the font's
  glyph-strip PNG.
- `assets/sounds/` — 11 baked WAV files (generated, not upstream — see below).
- `tools/gen_sounds.py` — the offline audio synthesizer (see below).
- `main.c` (top level) — the amalgamation entry point, mirrors
  `games/waternet/main.c`/`games/bullethell/main.c`.

## What had to change, and why

### Dialect syntax (mechanical, no behavior change)

- `typedef struct {...} Name;` / `typedef enum {...} Name;` (anonymous struct
  or enum + typedef) is **rejected outright** by this dialect's parser
  (VIRCON32_C_DIALECT.md §17.1) — every struct (`Vec2f`, `SAnimatedSprite`,
  `SBall`, `SStageConfig`, `SStage`, `SGame`) became a named `struct Name
  {...};`, used directly as `Name` per this dialect's C++-style
  struct-declares-a-type rule (no further call-site changes needed anywhere —
  the type name itself is unchanged). `SGame`'s nested unnamed-struct-typed
  members (`struct { int mIndexSel; } mMenu;` etc.) got the same treatment
  defensively (named `struct SGameMenu`/`SGameSplash`/`SGameAudio`/
  `SGameResources`), since this dialect's confirmed rejection of anonymous
  *union* members in exactly this shape (§17.1) strongly suggested the same
  for structs. `EMode` (enum) → `#define` constants + `typedef int EMode;`,
  this project's established convention (see `games/bullethell/src/
  powerups.h`).
- **No comma operator in a `for` loop's increment clause** — `for (...; i++,
  ind++)` / `for (...; i++, ball++)` all fail with `expected ')'`. Loops that
  only *read* the second variable from `i` (`AddScore`'s two loops) compute it
  inline instead (`int ind = level * MAX_SCORES + i;`). Loops that walked a
  pointer alongside the index (`SBall* ball` in `StageDraw`/
  `StageUpdatePhysics`, three places) switched to indexing `&stage->mBalls[i]`
  fresh each iteration instead — this also sidesteps a second, sharper problem
  with the naive fix of just appending `ball++;` to the end of the loop body:
  every one of those three loops has a `continue;` guard clause, and a
  manually-appended trailing increment would be *skipped* by `continue`
  (unlike a real for-loop's increment clause, which `continue` still runs) —
  computing the pointer from `i` avoids the whole issue by construction. The
  one genuinely side-effect-only comma use (`y += SOCKET_SIZE` in `StageDraw`'s
  socket-drawing loop, no `continue`/`break` inside) just moved to the last
  statement in the loop body, which *is* safe there.
- `Perpendicular()` returned `Vec2f` (2 words) **by value** — a hard compile
  error on this platform (function boundaries are one word only,
  VIRCON32_C_DIALECT.md §15). Reworked to the out-pointer idiom
  (`void Perpendicular(Vec2f* v, Vec2f* outResult)`); its one call site
  (`stage.c`, ball-collision response) updated to match.
- `CreateAnimationSprite()` returned `SAnimatedSprite` (8 words) **by value** —
  same issue, worse. Reworked the same way; its 3 call sites (`StageInit`'s
  explosion/grabber sprites, `StageAddBall`'s per-ball merge FX) updated.
- No `stdio.h` at all → no `snprintf`. Every `"%04d"`/`"%02d:%02d"`/
  `"Score: %d"` format string became `strcpy`/`strcat` plus a small
  `AppendIntPadded(buf, value, width)` helper (`utils.c`, built on `string.h`'s
  `itoa`) — the same pattern `games/bullethell`'s `appendInt` already
  established, generalized to support zero-padding.
- No `unsigned`, no `f`/`u` float/int literal suffixes, `Type name[N];` →
  `Type[N] name;` (array declaration order), `char*`/`const char*` → `int*`,
  `cosf`/`sinf` → `cos`/`sin` (this platform's `math.h` has only one floating
  type, so `sin`/`cos` already take/return `float`) — all the same
  now-familiar conversions from every prior port in this project.
- `static char buffer[128];` (function-local *persistent* buffers, used
  purely to avoid re-declaring the array every call) → plain non-static
  `int[128] buffer;` — safe here specifically because every use path always
  `strcpy`s a fresh value into `buffer` *before* ever `strcat`-ing onto it, so
  a fresh (garbage-content) automatic array each call behaves identically to
  the original's static one.
- `rand() % N` → `abs(rand()) % N` throughout `stage.c`: this platform's
  `misc.h` `rand()` returns a raw signed RNG register value (no documented
  non-negative guarantee, unlike glibc's `rand()`), so an unguarded `% N`
  could go negative. `RandomFloat()` (`utils.c`) rewritten the same way:
  `(abs(rand()) % 1000000) / 1000000.0` instead of `rand() / (RAND_MAX +
  1.0f)` (`RAND_MAX` doesn't exist on this platform either).
- `memset(&Game.mScoreboard, sizeof(Game.mScoreboard), 0);` — upstream has its
  `value`/`size` arguments **swapped** (a real, if harmless — globals are
  already zero-initialized — upstream bug: this zeroes 0 bytes, a no-op).
  Fixed to the correct order while porting.

### The one real architectural gap: procedural audio synthesis

Upstream builds all 11 of its sound effects **at runtime**, on every game
launch: `code/game.c` declares 11 `AudioNoteData[]` tables (frequency, shape,
attack/fade envelope, duration, volume), and `code/utils.c`'s
`_CreateAudioSample()` synthesizes each into a raw PCM buffer sample-by-sample,
handed to `pd->sound->sample->newSampleFromData()`.

**This has no possible implementation on Vircon32 at all.** The SPU
(`audio.h`) has no opcode to create or upload a sound at runtime — every
`sound_id` a game can ever play must be baked into the ROM at *build* time via
a `<sound>` XML entry, exactly the same hardware limitation this project's
shim already documents for runtime bitmap creation (`newBitmap()`'s "no opcode
to create or upload a texture at runtime", `shim/pd_impl_bitmap.h`).
`newSampleFromData()` cannot get a real implementation here, full stop — this
isn't a "not yet ported" gap, it's a permanent one, like the by-value-struct
and varargs gaps CLAUDE.md already documents as fundamental to this platform.

**The fix**: `tools/gen_sounds.py` replicates `_CreateAudioSample()`'s exact
synthesis algorithm (same per-shape waveform formulas, same attack/fade
envelope math, same continuously-advancing time base across a multi-note
sequence — upstream's `t` variable is *not* reset between notes, and the
script matches that) and bakes all 11 sounds to WAV files **at build time**
instead, registered by `src/vircon_assets.c` exactly like every other baked
asset in this project. Every `CreateAudioSample(Game.mPd, AudioDataXxx)` call
site in `game.c` became `Game.mPd->sound->sample->load("sound/xxx")` — a real,
already-implemented bridge (loads a pre-baked sound by its registered path,
same mechanism `loadImageAtPath`/`loadFont` already use for images/fonts).

Four of the eleven sounds (`grabempty`/`grabfull`/`shoot` use a `NoiseSquare`
shape, `mergedone` uses pure `Noise`) are **not bit-faithful** to what real
hardware produces: upstream reseeds its RNG from `getSecondsSinceEpoch()`
every run (`InitGame`'s `srand(...)`), so real hardware never produces the
same noise twice either — baking *one* fixed instance (Python's own RNG, seed
1 for reproducible builds) is a reasonable approximation for content that's
inherently non-reproducible on the original platform too. The other seven
(`Sin`/`Square` shapes: menu select/click, the 3 countdown beeps, the
game-over jingle) are fully deterministic and bit-faithful.

## Known simplifications (not bugs — see the sections above for why)

- The 4 noise-shaped sound effects are one fixed baked instance, not
  regenerated fresh (with genuine randomness) on every play, unlike upstream.
- No filesystem beyond the scoreboard save (`pd->file->open("scoreboard", ...)`)
  — matches this shim's existing single-named-file-per-open-call contract
  (`shim/pd_impl_file.h`), which this game's one save file already fits
  without any changes needed.
- The `#ifdef SHOW_DEBUG_TEXT` per-ball-ID debug overlay (upstream, never
  defined by the original build either) was dropped rather than converted —
  dead code on both platforms.

## Verification

Built clean, then verified via the WebEmulator + Puppeteer workflow
(`canvas_clip_capture.js` for the boot/menu screenshots, scripted key
sequences for the rest): splash screen animation, main menu navigation
(marker-arrow selection, all 5 entries), Easy-mode gameplay (ball spawning,
gravity/physics, wall bounces, crank-simulated aiming via L/R, grab-and-shoot
via Right, score/timer/ball-count HUD all correctly formatted), the pause
dialog (B to pause/resume, A to exit), and the scoreboard screen (real
`pd->file` read of a not-yet-existing save file, correctly falling back to
all-zero scores) — all correct on the first real build, no crashes, no hangs,
no shim gaps found. The custom registered font (`fonts/font-full-circle`,
proportional glyph-atlas, see `shim/pd_impl_text.h`'s font-atlas pipeline from
an earlier session) renders correctly throughout.
