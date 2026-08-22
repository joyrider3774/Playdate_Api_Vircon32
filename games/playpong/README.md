# PlayPong — Vircon32 port

A port of [PlayPong](https://github.com/NightFox-CR/PlayPong) (a two-paddle
Pong clone for Playdate by Cesar Rincon "NightFox", ~1,900 lines across a
`game/` module and his own small bundled "N'gine" mini-engine, `ngine/`) to
the Vircon32 fantasy console, built on this project's shim (`../../shim/`).
Real, previously-unmodified upstream C source. Unlike every joyrider3774
game ported so far in this project (which share one `Common.c`/
`GameFuncs.c` engine pattern), PlayPong has its own small, from-scratch
engine — a different but still straightforward architecture, exactly as
flagged going in.

Verified working end-to-end via the WebEmulator+Puppeteer workflow: the
N'gine splash screen, the NightFox&Co splash screen, the "PLAY PONG" title
menu (player-count select and points select, both correctly navigable),
and real interactive gameplay (paddles, ball physics/bounce, wall
collisions, the dashed center line, the scoreboard digits incrementing on
a point). Music and sound effects (menu blips, paddle/wall/point hits,
title voice-over) all play correctly — confirmed audible/state-correct via
the shim's own `isPlaying()` gating, which several of this game's own state
transitions wait on before proceeding.

## Directory layout

Upstream's own `game/`/`ngine/` two-folder split is kept as-is inside
`src/` (not flattened) — `src/game/` is PlayPong itself
(`game.c`/`welcome.c`/`menu.c`/`pong.c`/`vfx.c`/`defines.h`), `src/ngine/`
is the small bundled engine it's built on
(`ngn_system.c`/`ngn_input.c`/`ngn_load.c`/`ngn_sprite.c`/`ngn_sound.c`/
`ngn_collisions.c`/`ngn_defines.c`). `src/vircon_assets.c` (new, not part
of upstream) is the build-time asset-registration bridge. A `pd_api.h`
redirect shim sits in `src/`, `src/game/`, and `src/ngine/` separately —
nested quoted `#include`s resolve relative to the including file's own
directory on this platform, and every file under `game/`/`ngine/` does
`#include "pd_api.h"` itself (matching upstream's original include lines
unmodified), so each subdirectory needs its own redirect copy pointing at
the right relative depth.

## Two real, general shim bugs found and fixed this session

Both were found chasing real bug reports against this exact build (a
persistently black screen with working audio, then — once that was fixed —
every bitmap drawn in the wrong place) and root-caused by reading the
shim's own source, not by guessing. Both are pre-existing gaps in
`shim/pd_impl_sprite.h` that no earlier port ever surfaced, because no
earlier port in this project ever used a plain `setImage()`-only sprite as
its *entire* visual output the way this one does (every earlier sprite-
heavy port either draws custom shapes via `setDrawFunction`, or draws
bitmaps directly through `playdate->graphics->drawBitmap` without ever
routing them through the sprite system at all).

### Bug 1: `drawSprites()` never drew a sprite's plain `image` at all

`shim/pd_impl_sprite.h`'s own header comment openly documented this as a
known gap ("Sprites WITH an `image` will draw nothing until bitmap support
exists — documented gap, not silently broken") — but bitmap support
(`pd_impl_bitmap.h`'s `pd_impl_gfx_drawBitmap`) has existed and worked for
a long time; the gap was that `pd_impl_sprite_drawSprites()`'s per-sprite
dispatch only ever checked `sprite->drawFunction != NULL`, with the
`image`-only case left as a bare comment
(`// else if( sprite->image != NULL ) - bitmap drawing not implemented yet`)
and no actual code. Every sprite this game creates
(`ngn_sprite.c`'s `NGN_Sprite_Create`) only ever calls `setImage()`, never
`setDrawFunction()` — so with this gap in place, the *entire* game
(splash screens, title, paddles, ball, scoreboard, win messages) rendered
nothing at all, every frame, forever — a persistently black screen — while
sound worked completely normally, since it's fully independent of the
sprite/draw path. This is exactly the failure signature a "sound works,
nothing draws" report would produce.

**Fixed** in `shim/pd_impl_sprite.h`: the per-sprite dispatch now also
takes the `sprite->image != NULL` branch (when no `drawFunction` is set),
calling `pd_impl_gfx_drawBitmap(sprite->image, (int)bounds.x, (int)bounds.y,
sprite->imageFlip)` — `bounds` (from `pd_impl_sprite_getBounds`) is already
top-left, matching `drawBitmap`'s own `(x,y)`-is-top-left contract exactly,
so no extra conversion was needed. Clip-rect/stencil push/pop around the
draw call now wraps both branches uniformly (previously only wrapped
`drawFunction`). `pd_impl_sprite.h` now `#include`s `pd_impl_bitmap.h`
directly (guarded, so a harmless no-op wherever it was already pulled in
first via `pd_impl_all.h`'s own ordering) so this file keeps compiling
standalone for any probe that includes it without going through
`pd_impl_all.h`.

### Bug 2: `setImage()` never auto-sized the sprite's bounds

Fixing bug 1 made every image genuinely draw — but in the *wrong place*:
every full-screen splash image showed only its bottom-right quarter,
confined to the bottom-right quadrant of the screen instead of filling
the centered play area. Root cause, found by comparing against the
reference `Playdate_Api_SDL2` implementation (`pd_api_sprite.cpp`'s own
`pd_api_sprite_setImage`, which calls
`setBounds(x - w*centerX, y - h*centerY, w, h)` right after assigning the
bitmap — i.e. real Playdate hardware auto-sizes a sprite's bounds to its
image's own dimensions on every `setImage()` call, keeping the sprite's
current position/anchor fixed): this shim's own `pd_impl_sprite_setImage`
only ever stored the `image`/`imageFlip` fields — `sprite->width`/`height`
silently stayed at `newSprite()`'s `0.0` default forever unless a game
separately called `setSize()`/`setBounds()` itself. With `width`/`height`
both `0`, `pd_impl_sprite_getBounds`'s own formula
(`x - width*centerX`) collapses to just `x` — the sprite's **center**
position, not its top-left corner — so every image-only sprite in this
game drew shifted right/down by exactly half its own width/height. This
class of bug was completely invisible before Bug 1 was fixed (a sprite
that draws nothing has no wrong position to notice), and none of this
project's other sprite-heavy games ever called plain `setImage()` at all
(grepped to confirm — every one of them uses `setDrawFunction` instead),
so nothing before this port ever exercised this code path.

**Fixed** in `shim/pd_impl_sprite.h`'s `pd_impl_sprite_setImage`: now also
sets `sprite->width = image->width; sprite->height = image->height;`
whenever a non-NULL image is assigned — semantically equivalent to the
reference's explicit `setBounds` recomputation (since our `x`/`y` already
represent the sprite's *center*, updating only `width`/`height` and
leaving `x`/`y` untouched keeps the center fixed exactly the same way the
reference's `x - w*centerX` / `+ w*centerX` round-trip does), just without
the redundant bounds round-trip.

**Regression checked**: every probe/game that touches
`shim/pd_impl_sprite.h` (`probes/p3_gfx_sprite`, `probes/p8_sprite`,
`probes/p12_all`, `probes/p19_clip_stencil`, `games/waternet`,
`games/kaesugaesu`, `games/rubido`, `games/bunnymark`) still compiles
clean after both fixes. No other existing game in this project calls
`setImage()` on a sprite at all (confirmed by grep), so the fix is purely
additive for every one of them — nothing exercised the newly-added code
path before this port, and nothing had a wrong-value dependency on the old
(always-zero) `width`/`height` behavior either.

**A real infrastructure lesson from chasing both of these, worth recording
for any future session working in this repo concurrently with others**:
this project's shared `C:\github\WebEmulator\DesktopEmulator\WebBuild\`
directory is a genuine race condition when multiple ports/sessions are
being verified at the same time — a `cp` of this port's own `.v32` into
that shared folder can be silently overwritten by a different, unrelated
game's own verification pass before Puppeteer ever screenshots it,
producing a screenshot of the *wrong game* that looks exactly like a
real bug (confirmed here: an early screenshot genuinely showed an
unrelated "BLIPS" title screen instead of PlayPong's). The fix used for
the rest of this session: copy the WebEmulator's build output into a
private, session-scoped scratch directory and serve *that* instead of the
shared one, and `md5sum` the `.v32` right before every screenshot run to
positively confirm it's still this port's own build. Also worth knowing:
Chrome's own HTTP cache can serve a stale `game.v32` across supposedly-
fresh `puppeteer.launch()` calls against the same `localhost` port — an
apparently-unfixed bug can actually be a stale screenshot; call
`page.setCacheEnabled(false)` (and/or use a fresh port) before trusting a
"still broken" result after a real source fix.

## Dialect conversions

Every one of these is an already-established class of change from earlier
ports (see `VIRCON32_C_DIALECT.md` and other `games/*/README.md` files) —
applied here at real volume for the first time against a game with its own
small custom engine rather than one shared community engine:

- **`static` dropped from every module-level global/function** (unsupported
  on this platform) — and because PlayPong's `welcome.c`/`menu.c`/`pong.c`
  each independently declare several *identically-named* private helpers
  (`Start`/`Init`/`Load`/`Create`/`Render`/`CleanUp`/`Update`/`Logic`/
  `StFadeIn`/`StFadeOut`) and state vars (`state`/`next_state`,
  `background_img`/`background_spr`), amalgamating them into one
  translation unit meant every one of them needed a unique per-module
  prefix (`Wel_`/`wel_`, `Mnu_`/`mnu_`, `Png_`/`png_`) — a purely mechanical
  but very real rename pass, not a style choice. `game.c`'s own top-level
  state machine got `App`/`app` for the same reason. Two modules
  (`menu.c`/`pong.c`) each have TWO state machines internally (an outer
  screen-flow one and an inner page/gameplay one) — only the ones that
  actually collided with another module needed renaming; each module's own
  inner state machine, already uniquely named upstream, was left as-is.
- **`enum { STATE_IDLE, ... };`** (no `enum` keyword at all on this
  platform, not even tagged) → `#define` int constants, per-module-
  prefixed for the same collision reason as above — `menu.c`'s and
  `pong.c`'s own outer `STATE_*` sets use the SAME names at DIFFERENT
  values (e.g. `STATE_FADE_IN` is `4` in one and `3` in the other), a real
  value mismatch once macro-expanded into one shared namespace, not just a
  naming clash.
- **`typedef struct Vector2 {...} Vector2;`-style named-struct-plus-
  redundant-same-name-typedef** → bare, non-typedef'd struct definitions
  throughout (`Vector2`/`Size2` in `ngn_defines.h`; `PlayerStruct`/
  `BallStruct`/`AiStruct`/`GameDataStruct` in `pong.c`) — the tag is
  directly usable as a type once defined, matching every other port's own
  convention.
- **Nested, named-inline struct-body fields** — two different shapes of
  this, both hoisted to top-level, non-nested struct definitions out of
  caution (not proven broken, just never proven to work anywhere in this
  project either, and cheap to avoid): `ngn_input.h`'s `InputVars` nested
  FOUR struct bodies as fields (`struct dpad {...} dpad;` etc, flattened to
  `DPadState`/`ButtonState`/`CrankState`/`AccelState`); `pong.c`'s
  `PlayerStruct`/`BallStruct` each nested one (`struct StageBoundaries
  {...} stage_bounds;` / `struct BallCollisions {...} collisions;`,
  hoisted to top-level `StageBoundaries`/`BallCollisions`).
- **A real by-value-struct-crossing-a-function-boundary compile error**:
  `pong.c`'s `GetNewAngle(PlayerStruct paddle)` /
  `GetServiceAngle(PlayerStruct paddle)` both take a 12-word struct BY
  VALUE upstream — converted to `PlayerStruct*` (the standard out-pointer
  idiom, `VIRCON32_C_DIALECT.md` §15.2), every call site updated to pass
  `&png_paddle_left`/`&png_paddle_right`.
- **Two real ternary operators** (this dialect has none at all):
  `PaddleRightUpdate`'s crank-angle unwrap
  (`(angle > 180.0f) ? (360.0f - angle) : angle`) and `AiService`'s
  coin-flip (`(... >= 127) ? true : false`) — both rewritten to if/else.
- **`static const float`/`static const int8_t` module constants** (dozens
  of them — `VERTICAL_OFFSET`, `PLAYER_SPEED`, `CURSOR_X`, `DELAY`,
  `FADE_BLOCK_SIZE`, etc.) → plain, non-`const` `float`/`int`. `const`
  itself compiles fine on this platform, but ASSIGNING a `const`-qualified
  value into a non-const target is rejected here ("discards const
  qualifier", `VIRCON32_C_DIALECT.md` §17.1) — e.g.
  `mnu_time_out = mnu_MENU_TIME_OUT;` fails outright if
  `mnu_MENU_TIME_OUT` is declared `const`. This bit nearly every module-
  level constant in the game, since almost all of them get read into a
  plain (non-const) local or global somewhere. Simplest fix, matching the
  dialect doc's own advice: drop `const` rather than thread qualifiers
  through every read site.
- **`int8_t`/`uint8_t`/`int32_t`/`uint32_t`** → `int` throughout (no
  sub-word or unsigned integer types on this platform at all) — this
  touched essentially every struct field and function signature in the
  game, `Menu()`'s packed `uint32_t` return value included (the
  `0xFFFFFFFF` "still running" sentinel and the packed
  `points<<8 | players` result both behave identically as a plain 32-bit
  `int`).
- **`fabsf`/`cosf`/`sinf`** → `fabs`/`cos`/`sin` (no `f`-suffixed math
  functions on this platform — everything is already single-precision
  `float`), and every float literal's trailing `f` suffix dropped
  (`12.0f` → `12.0`) — rejected by this dialect's lexer.
- **`playdate->sprite->getBounds(sprite)` returning `PDRect` by value** (4
  floats) → the out-pointer form (`PDRect bounds;
  playdate->sprite->getBounds(sprite, &bounds);`), the one spot in
  `ngn_collisions.c` this game's own code touched a by-value-struct API.
- **`playdate->system->formatString(&path, "data/sprites/numbers/
  n%d_39x55.png", i)`** (variadic, doesn't exist on this platform at all)
  → Vircon32's real `itoa()` plus manual `strcpy`/`strcat` building this
  port's own asset-registry name (`"graphics/n" + i`) directly into a
  small fixed stack buffer — the upstream heap-allocated `char* path`
  (fresh every loop iteration via `formatString`, freed once after the
  loop via `realloc(path, 0)`) is gone entirely, needing no alloc/free at
  all any more. The handful of other `logToConsole` calls with `%s`
  format specifiers (`ngn_load.c`, `ngn_sound.c`) became manual
  `strcpy`/`strcat` concatenation; the several plain-string
  `logToConsole("...")` calls (no format spec) needed no change at all.
- **`typedef void (*NGN_System_UpdFnc)(void);`** (the standard C raw
  inline function-pointer syntax) → `typedef void(void) NGN_System_UpdFnc;`
  then declared as `NGN_System_UpdFnc* f` wherever used — this dialect
  requires a function *signature* to be `typedef`'d into a named type
  first; the raw inline form is a hard compile error
  (`VIRCON32_C_DIALECT.md` §2).
- **`const char*`/`const char *path`** → `int*` throughout (strings are
  plain int-arrays on this platform, `const` dropped project-wide).
- **A declared-but-never-defined, never-called function is a compile
  error here** (no linker, so unlike standard C this isn't just a
  link-time non-issue) — `vfx.h` declared `void Vfx_Init(void);`, but
  `vfx.c` never defines it and nothing anywhere calls it (confirmed by
  grep) — same class of dead-declaration finding as `games/bunnymark`'s
  own `terminate()`. Dropped the unused prototype.
- **A real, harmless, faithfully-ported upstream bug**: `ngn_system.c`'s
  `NGN_System_CallbackFunction` has `} else if (kEventTerminate) {` —
  missing the `event ==` comparison, so this branch is unconditionally
  true (`kEventTerminate` is the nonzero constant `6`) and this whole
  `else if` always returns early for every event except `kEventInit`.
  Since this game never actually handles any other event in its own
  `switch` below anyway (an empty `default:` case), the bug has zero
  observable effect — ported exactly as upstream wrote it rather than
  "fixed", matching this project's own convention of only correcting bugs
  that actually change behavior.

## Asset pipeline

- **22 images** (splash screens, title/menu screens, gameplay background,
  10 scoreboard digit sprites, paddle/ball/cursor sprites, 2 win-message
  images) — all registered as single-region textures via
  `pd_impl_gfx_registerBitmap()`. No bitmap TABLE/sprite-sheet-cropping
  needed anywhere — every image this game uses is already a single,
  independent PNG upstream (unlike the `DrawBitmapSrcRec`-style runtime-
  crop pattern several joyrider3774 games needed converting away from).
- **No font at all** — confirmed by grep: this game never calls
  `setFont()`/`drawText()`/`loadFont()` anywhere. Every piece of on-screen
  text (title, menu options, "PLAY PONG", credits, the scoreboard digits,
  the win messages) is pre-rendered into an image or a 10-frame digit
  sprite set upstream — there was nothing to bake a font for.
- **9 sound effects** (menu select/OK blips, paddle/ball/wall hits, game-
  point chime, two win stingers, the N'gine splash voice line, the title
  "PLAY PONG" voice line) — plain WAV, converted with `wav2vircon` exactly
  like every other port.
- **2 music tracks, converted from upstream's `.mp3` to `.wav`** —
  Vircon32's `wav2vircon` only accepts WAV input at all (no MP3 decode
  anywhere in this toolchain), and upstream ships its background music as
  `menu.mp3`/`game.mp3`. Converted once, offline, via a real `ffmpeg`
  binary (obtained through the `imageio-ffmpeg` PyPI package, which bundles
  a portable Windows `ffmpeg.exe` — no internet-facing `ffmpeg` install was
  otherwise available in this environment) to 44.1kHz mono 16-bit PCM WAV,
  then run through the normal `wav2vircon` pipeline like any other sound.
  This is a one-time asset-prep step, not a build-time dependency — the
  resulting `assets/music/*.wav` files are checked in and `Make.bat` never
  invokes `ffmpeg` itself.

## Build

```
cd games/playpong
Make.bat
```

Produces `bin/playpong.v32`. Same toolchain/workflow as every other game
in this project (see the root `CLAUDE.md`). Controls: D-PAD up/down moves
the left paddle, the crank (simulated via the L/R shoulder buttons on this
shim — see `CLAUDE.md`'s "real simulated crank" entry) moves the right
paddle, A/B serve and confirm menu selections.
