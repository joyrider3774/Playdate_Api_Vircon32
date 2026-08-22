# Bunnymark — Vircon32 port

A port of [Bunnymark](https://github.com/Timofffee/bunnymark-playdate) (a
classic "how many bouncing sprites can this platform draw before it slows
down" FPS benchmark, ported to Playdate from raylib's own
[textures_bunnymark example](https://github.com/raysan5/raylib/blob/master/examples/textures/textures_bunnymark.c))
to the Vircon32 fantasy console, built on this project's shim (`../../shim/`).
Real, previously-unmodified upstream C source (`main.c`/`game.c`/`game.h`,
~200 lines total) - by a wide margin the smallest and simplest port done in
this project so far: no by-value struct crossing a function boundary
anywhere in the whole game, no `enum`, no multi-file scene/state-machine
architecture, just one update loop.

Verified working end-to-end via the WebEmulator+Puppeteer workflow: boots
straight to the benchmark screen (FPS counter + "bunnies: 0" + an empty
bordered play area), pressing A adds 1 bunny, pressing B adds 100 - each
spawned bunny bounces around inside the bordered play area, correctly
rendered as the real `wabbit_alpha` sprite. Verified at 200 bunnies on
screen at once, still pinned at 60 FPS - Vircon32's GPU draws a 32x32
texture blit cheaply enough that this platform doesn't even start to sweat
at the bunny counts this quick test reached (matches this project's own
established finding that plain texture/region draw calls are O(1) GPU
primitives, not per-pixel CPU work - see CLAUDE.md's various fillRect/
drawRect performance entries from earlier ports).

## Dialect conversions

All standard, previously-established classes of change (see
`VIRCON32_C_DIALECT.md` and every other `games/*/README.md`) - this game's
small size meant very few of them were actually needed:

- **`static` dropped** from every global/helper (`pd`, `bunnies`,
  `bunniesCount`, `pressed`, `texBunny`, `isButtonDown`/`isButtonPressed`/
  `isButtonUp`, `loadImageAtPath`) - unsupported on this platform, and
  `inline` (on the three `isButtonXxx` helpers) was dropped right alongside
  it for the same "no established meaning here, so don't keep it" reason
  used throughout this project. None of this file's names collide with
  anything else in this single-file game, so no renaming was needed.
- **`typedef struct Vector2 {...} Vector2;` / `typedef struct Bunny {...}
  Bunny;`** (anonymous structs) → bare, non-typedef'd tags - the bare tag is
  directly usable as a type once defined. Neither struct is ever passed by
  value across a function boundary anywhere in this game (only accessed
  through `bunnies[i].field` or a whole-array pointer) - the only port in
  this project so far that needed **zero** out-pointer/by-value-struct
  conversions at all.
- **`const char*` → `int*`** (`loadImageAtPath`'s `path` param, its local
  `outErr`) - strings are plain int-arrays on this platform, `const`
  dropped project-wide.
- **No variadic `logToConsole`/`formatString`** (this shim's
  `playdate_sys` doesn't have `formatString` at all, and `logToConsole` is
  reduced to a single already-formatted string - see `pd_api_sys.h`'s own
  header comment) - `loadImageAtPath`'s three `%s`-format log lines became
  manual `strcpy`/`strcat` concatenation; `drawBunnies`'s `"bunnies: %d"`
  HUD text became Vircon32's real `itoa()` into a small fixed stack buffer.
  Upstream's `char *countText` (a global, heap-allocated fresh every frame
  by `formatString` then freed) is gone entirely - a local `int[32]` stack
  buffer replaces it, needing no alloc/free at all any more.
- **A genuinely undefined function prototype is a compile error here, not
  just at link time** - a new finding for this project. Upstream's
  `game.h` declares `void terminate(void);`, but the function is never
  defined anywhere (its one call site in `main.c` is commented out) - real
  C tolerates a declared-but-never-defined, never-called function (it would
  only be an error if something actually tried to link against it); this
  dialect has no linker at all and rejects it outright at compile time
  ("function 'terminate' has been declared but not fully defined"), even
  though nothing calls it. Fixed by simply dropping the unused prototype.
- **`rand()`/`srand()` needed no change at all** - confirmed working
  out-of-the-box on this platform (Vircon32's own math.h/misc.h), matching
  the same pattern already proven by `games/kaesugaesu`'s own `App.c`.

## The font (not part of upstream's own explicit source, but matches what real hardware actually shows)

Upstream's `game.c` never calls `setFont()` anywhere - every `drawText()`/
`drawFPS()` call relies entirely on real Playdate hardware's own documented
default system font. That default, per Panic's SDK convention, is
**Asheville-Sans-14-Light** - confirmed by checking what's actually bundled
in this repo's own real `Bunnymark.pdx`/`Source` build output and in the
reference `Playdate_Api_SDL2` project's own bunnymark port
(`Source_bunnymark/System/Fonts/`) - both ship this exact font file even
though the game's own source code never references a font path string at
all (real Playdate's SDK bundles and wires it up implicitly).

This shim's own default (whenever a game never calls `setFont()`) falls
back to the Vircon32 BIOS font instead - a real, working default, but
visually nothing like what a real Playdate shows. Rather than leave this
port looking meaningfully different from the real device for no reason,
`setupGame()` gained one added `pd->graphics->setFont(...)` call selecting
a real registered Asheville-Sans-14-Light (`src/vircon_assets.c`) - the
only line in this whole port that isn't a straight translation of an
existing upstream call, and it doesn't touch any of the game's own actual
logic. The glyph-table PNG and its real `.fnt` metrics file come directly
from the reference SDL2 project's own bundled copy; per-glyph advance
widths were extracted via `tools/fnt_to_widths.py` (unmodified copy of the
script `games/bullethell/tools/` introduced) - unlike
`games/playing-with-blocks`'s monospace Public-Pixel font, Asheville Sans
is genuinely proportional.

## Asset pipeline

- **Image**: `wabbit_alpha.png` (32x32, the only image this game's source
  actually loads - `test.png`/`watergrass*.png` and the `.bmp` copies
  sitting alongside it in `Source/images/` are unrelated, unreferenced
  template/test assets, left out of this port's own `assets/`). Registered
  as a single-region texture via `pd_impl_gfx_registerBitmap()`.
- **Font**: see above. Only 6 rows (96 cells >= 95 ASCII glyphs actually
  used) of the source table PNG's real 20 rows are registered, matching
  the same "register only what's looked up" convention as every other
  font in this project.
- **No sound** - `checkers.wav`/`draw.wav` (and their `.pda`/`.zip`
  companions) sitting in `Source/` are also unrelated/unreferenced -
  grepped the actual game source to confirm zero sound-API calls anywhere
  before deciding not to bake them.

## Build

```
cd games/bunnymark
Make.bat
```

Produces `bin/bunnymark.v32`. Same toolchain/workflow as every other game
in this project (see the root `CLAUDE.md`). Controls: A adds 1 bunny, B
adds 100 (both edge-triggered on press, not continuous-while-held -
matches upstream's own `isButtonDown()` helper, which is actually
implemented against `getButtonState`'s PUSHED output despite its name, not
the CURRENT/held output - preserved exactly as upstream wrote it, not
"fixed", since it's a real, working, faithfully-ported behavior rather
than a platform-conversion issue).
