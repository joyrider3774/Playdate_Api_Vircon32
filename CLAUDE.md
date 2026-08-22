# Playdate_Api_Vircon32

Goal: reimplement enough of the Playdate C API (`pd_api.h`) as a Vircon32 cartridge
library so Playdate game source can be rebuilt for the Vircon32 fantasy console,
mirroring what [Playdate_Api_SDL2](../Playdate_Api_SDL2) does for desktop/SDL2.

Read [VIRCON32_C_DIALECT.md](VIRCON32_C_DIALECT.md) first — it's the dialect
reference (word-addressed memory, one-word function boundary, no linker, no
varargs, function-pointer idiom, etc.), written during an earlier Box2D port and
reused here since the constraints are platform-wide, not project-specific.

Reference material lives outside this repo:
- `C:\github\Playdate_Api_SDL2\src\srcstub\pd_api*.h` / `pd_api_*.cpp` — the real
  Panic `pd_api.h` headers (source of truth for the ABI we're targeting) plus the
  SDL2 reimplementation (~17.5K lines) to use as a **feature-scope reference**, not
  a literal thing to port line-by-line (it's C++/STL; this project is single-TU
  Vircon32 C).
- `C:\utils\vircon32\DevTools\include\*.h` — the actual Vircon32 stdlib headers
  (`video.h`, `input.h`, `audio.h`, `misc.h`, `string.h`, `math.h`, `time.h`,
  `memcard.h`). Full implementations, thin `asm` wrappers — read these directly
  rather than trusting memory of them.
- `C:\utils\vircon32\DevTools\compile.exe` / `assemble.exe` / `packrom.exe` — the
  toolchain (`compile.exe x.c -o obj\x.asm` → `assemble.exe obj\x.asm -o
  obj\x.vbin` → `packrom.exe x.xml -o bin\x.v32`). `C:\utils\vircon32\Emulator\Vircon32.exe rom.v32` runs a built ROM.
- `C:\github\WebEmulator` — a WebGL/WASM build of the Vircon32 emulator
  (`DesktopEmulator`/`VirconDefinitions`, see its own `BUILD.md`). Worth
  revisiting if headless/scriptable visual verification of probe ROMs (rather
  than eyeballing the native `Vircon32.exe` GUI window) becomes worthwhile —
  not yet used for anything in this project.
- `C:\github\Asteroids_Vircon32\draw_primitives.h` — the standard community trick
  for rect/line/circle drawing with no runtime pixel-write opcode: select the BIOS
  white-pixel region (`select_texture(-1); select_region(256)`), then
  `set_drawing_scale`/`set_drawing_angle` + `set_multiply_color` to stretch/rotate/tint
  that one pixel into rects, lines, circles. This is the answer to "how do you draw
  arbitrary primitives with no framebuffer" — reuse and extend it (triangle/polygon
  fill, ellipses, round-rects) rather than reinventing.

## Scope decision (2026-08-20)

Chose **"Full API shim, breadth-first"**: stub every subsystem's struct/function
surface first so nothing blocks compilation of a real game, then fill in real
implementations subsystem by subsystem. Scope matches what Playdate_Api_SDL2
itself already implements (see its README "Implemented"/"Not Implemented" lists) —
no point going deeper than the reference project on subsystems no shipped game
actually needs:

**In scope for real implementation:** graphics primitives/bitmaps/fonts/sprites,
system/input (buttons + simulated crank), sound (FilePlayer/SamplePlayer only),
file I/O (via `embedded` ROM data + the one memcard block), JSON decode/encode.

**Stub-only (matches SDL2 shim's own "Not Implemented" list):** PDSynth and all its
signal/LFO/envelope/instrument/sequence/track machinery, all sound effects
(TwoPoleFilter/OnePoleFilter/BitCrusher/RingModulator/DelayLine/Overdrive),
tilemap, video/videostream, Lua, scoreboards, network. These get opaque
pointer-typed structs and no-op functions so the struct layout compiles and
`pd->whatever` is never a dangling/missing field — but no working behavior.

## Known hard architectural facts (not design choices — verify before disputing)

1. **By-value struct returns/params >1 word are a compile error**, not just
   inadvisable (`VIRCON32_C_DIALECT.md` §15.1, verified against the real
   compiler). `PDRect` (4 floats) and `LCDRect` (4 ints) are both used **by value**
   throughout the real `pd_api.h` (`getBounds`, `getCollideRect`, `LCDMakeRect`,
   `addDirtyRect`, etc.). Every one of those must become an out-pointer form
   (`b2Vec2` idiom, §15.2). **This means "recompile Playdate game source
   unaltered" is not fully achievable even in principle on this platform** — any
   game call site using an affected function by value needs editing. Say this
   plainly to the user rather than implying a drop-in shim; scope the compat
   macros to reduce the edit surface, don't promise it away.
2. **No `...`/varargs at all.** `logToConsole`/`error`/`formatString` are
   variadic in real `pd_api.h`. Fixed-arity replacements only — another source of
   required call-site edits wherever a game uses `%`-style formatting through
   these.
3. **No filesystem.** Real Playdate `file` API (`open`/`mkdir`/`listfiles`,
   arbitrary named files) has zero equivalent — only one fixed-size memory-card
   block (`memcard.h`: `card_read_data`/`card_write_data`, raw offset+size, no
   names/directories). Plan: read-only assets become `embedded` ROM arrays chosen
   at build time (the native Vircon32 idiom); save data packs into one fixed
   layout at a fixed memcard offset. Runtime `listfiles`/arbitrary-path opens have
   no answer.
4. **Single translation unit, no linker.** The whole shim + game is one
   `#include` amalgamation compiled in one `compile.exe` invocation, same pattern
   as `VirconBox2d/`.
5. **1bpp framebuffer (`getFrame`/`getDisplayFrame`) has no hardware
   equivalent** — model it as `int[LCD_ROWSIZE * LCD_ROWS]` (one word per
   conceptual byte, same bit-packing math as real Playdate, ~4x the RAM but
   trivial at this scale) and replay it via the `draw_primitives.h` technique.
   **Performance is the real risk, not correctness**: naive per-pixel replay is
   ~96,000 draws/frame against a ~250,000-instruction/frame budget at 60fps
   (dialect doc §16) — dead on arrival. Must batch **runs** (contiguous same-color
   horizontal spans → one scaled rect draw), not individual pixels. Flag any game
   that writes dense per-pixel dithering to the raw buffer every frame as a likely
   perf outlier needing its own pass.
6. Screen size/aspect mismatch: Playdate is 400×240 (5:3), Vircon32 is 640×360
   (16:9). No clean integer scale — plan on centered letterboxing at some
   fixed integer or fractional scale, decide once the rest of the core loop works
   rather than blocking on it now.

## Additional dialect facts found while building the shim (beyond VIRCON32_C_DIALECT.md)

- **A bare string literal works directly as a function-call argument**, not
  just as a declaration initializer (`strcmp("hello", "hello")` compiles
  clean - `probes/p6_strlit_arg/`). Earlier shim code (`pd_impl_json.h`)
  played it safe with named globals instead, out of caution before this was
  confirmed - that pattern is now known to be unnecessary but wasn't worth
  going back to simplify; new code can use literals directly.

## Status

### Verified (2026-08-20): the core ABI pattern compiles AND runs clean

`probes/p1_struct_forward_and_fnptr.c` — compiled, assembled, packed, and run in
the real emulator (process stayed alive through "Starting main loop", no fault,
killed manually after ~3s) confirming, in one shot, everything the whole shim
design depends on:

- **Forward-only (opaque, no body) struct declarations work**: `struct
  LCDBitmap;` with the body given later compiles clean.
- **Cross-referencing structs by pointer across a forward declaration works**:
  `LCDSprite` holds `LCDBitmap* image` before `LCDBitmap`'s body is seen.
- **The typedef'd-function-pointer idiom works as a struct field**, i.e. the
  actual `pd_api.h` "struct of function pointers" ABI shape:
  `typedef void(PDRect*) GetBoundsFunc; struct playdate_sprite { GetBoundsFunc*
  getBounds; };`, assigned via `&function` and called through the field.
- **Nested "API root struct holding pointers to subsystem structs" works** —
  the `PlaydateAPI{ playdate_sys* system; playdate_sprite* sprite; }` shape
  itself, not just individual subsystem structs.
- The PDRect-style out-pointer return idiom (§15.2 of the dialect doc) was
  exercised again here in the sprite-API shape specifically, not just Box2D's
  math functions.

This means the real blocker risk was language-level plausibility, and that's now
closed — remaining work is volume (translating ~150 function signatures across
subsystems) and the known architectural facts above (by-value struct/varargs
call-site edits, no filesystem, framebuffer batching), not "will the ABI shape
even compile."

### Headers written and verified (compile + assemble + pack + run clean) so far

All under `include/pd_api/`, one typedef per struct field (probe-proven pattern,
see `pd_api_sys.h`'s header comment):

- `pd_api_core.h` — shared enums (as `int` + `#define`, not real `enum`, to dodge
  the "int → enum is not implicit" trap on bitwise-OR'd flags like `PDButtons`),
  `LCDRect`/`PDRect`, `PDDateTime`, `PDInfo`.
- `pd_api_sys.h` — full `playdate_sys` (system/input/menu/time), ~40 fields.
  Variadic functions (`logToConsole`/`error`/`formatString`/`vaFormatString`/
  `parseString`) reduced to single-string, no-format signatures — **permanent**
  gap (§ above), not deferred.
- `pd_api_gfx.h` — full `playdate_graphics`, ~60 fields. Only
  `checkMaskCollision`'s trailing `LCDRect` needed a by-value→pointer change;
  everything else in this subsystem was already scalars/pointers in the real
  API. `video`/`tilemap`/`videostream` are empty placeholder structs (out of
  scope, matches the SDL2 shim).
- `pd_api_sprite.h` — full `playdate_sprite`, ~55 fields. The subsystem hit
  hardest by the one-word rule: `setBounds`/`getBounds`/`addDirtyRect`/
  `setClipRect`/`setClipRectsInRange`/`setCollideRect`/`getCollideRect`, and the
  game-provided `LCDSpriteDrawFunction` callback (two `PDRect` params) all
  needed the out-pointer conversion.

Verified via `probes/p2_sys/` (sys.h alone) and `probes/p3_gfx_sprite/` (gfx.h +
sprite.h together, including the PDRect/LCDRect conversions and placeholder
structs) — each compiled, assembled, packed, and ran in the real emulator
without faulting.

**Confirmed along the way:** nested quoted `#include`s resolve relative to the
including header's own directory (GCC-style), not just the top-level source
file's — so `include/pd_api/*.h` can `#include "pd_api_core.h"` (bare filename)
and be `#include`d from anywhere via a relative path to reach them.

### Vertical slice: proven end-to-end, visually, not just "compiles" (2026-08-20)

`shim/pd_impl.h` has the first REAL (non-stub) implementations: `playdate_sys`
buttons + `setUpdateCallback`, `playdate_graphics` `clear`/`fillRect` (via
`shim/draw_primitives.h`, copied from `Asteroids_Vircon32` - the BIOS
white-pixel-region trick). `examples/demo1/` is a genuine "game" (`game.c`)
that only touches `PlaydateAPI` - exactly like real ported source would -
moving a filled square with the d-pad through `getButtonState`'s
pushed/current/released edge detection.

Compiled, assembled, packed, and **visually confirmed running correctly** -
white background, black square, moving on `ArrowRight`/`ArrowDown` - via the
**WebEmulator + Puppeteer playtesting workflow** (now the standard approach,
replacing the native `Vircon32.exe` GUI which has a blocking memory-card-error
modal dialog on this machine's path setup that got in the way):

- Build once per source change: `source /c/github/emsdk/emsdk_env.sh` then
  `bash build_web.sh` from `C:\github\WebEmulator\DesktopEmulator` → output in
  `WebBuild/`.
- Copy the built `.v32` to `WebBuild/game.v32`, serve `WebBuild/` with any
  static server (e.g. `python3 -m http.server 8877`).
- Screenshot/drive it with **`C:\github\emsdk\node\22.16.0_64bit\bin\node.exe`**
  (the user asked specifically for emsdk's node, not any system node) running
  `scripts/screenshot_web.js <url> <outfile.png> [waitMs]` (Puppeteer, via
  `puppeteer-core` + a real Chrome install at
  `C:\Program Files\Google\Chrome\Application\chrome.exe`, found in
  `C:\github\node_modules`). `scripts/screenshot_web_input.js` additionally
  holds keyboard keys (`page.keyboard.down`/`up`) to drive gameplay input.
- **Known timing gotcha**: the BIOS splash screen's boot time is variable
  under headless/cold-start WASM - observed anywhere from ~3s to >3.8s before
  the cartridge actually starts running. An input sent too early lands during
  the splash and is silently dropped (this produced a confusing "Down moved
  the square but Right didn't" result that was purely a wait-time race, not a
  real bug - diagnosed by taking before/during-hold/after screenshots in one
  run). **Wait at least 5-6s after the canvas click before sending any input
  or trusting a screenshot as "the game's real state."**
- Not (yet) automated as a repeatable regression check - this was one-shot
  manual verification. Worth turning into a proper "does this ROM boot to a
  green/expected screen" harness (mirroring the Box2D port's own green/red
  convention, VIRCON32_C_DIALECT.md §15.3) if this project keeps growing.

### Full ABI shape: done (all of `include/pd_api/`)

Every subsystem header is written and compiles as one amalgamation
(`probes/p4_full_api/`): `pd_api_core.h`, `pd_api_sys.h`, `pd_api_gfx.h`,
`pd_api_sprite.h`, `pd_api_sound.h` (real: source/channel/fileplayer/sample/
sampleplayer; placeholder: synth/lfo/envelope/effects/sequence/track/
instrument), `pd_api_file.h`, `pd_api_json.h` (real, including the
`json_value`/`json_reader` by-value→pointer fixes and bitfield removal),
`pd_api_display.h` (real, all-scalar), `pd_api_lua.h`/`pd_api_scoreboards.h`
(full placeholders - out of scope, see their own file headers for why), tied
together by `include/pd_api.h`'s `PlaydateAPI` root struct + forward-declared
`eventHandler`.

### playdate_graphics vector primitives: full batch added and visually verified (2026-08-20, session 2)

`shim/pd_impl.h` now has real bodies for the entire "no asset pipeline needed"
slice of `playdate_graphics`: `setBackgroundColor`, `drawRect`, `setPixel`,
`drawLine` (including width>1 as a rotated filled rect, not just the 1px
case), `fillTriangle`, `fillPolygon` (even-odd rule, capped at
`PD_MAX_POLYGON_POINTS`=64 vertices, `kPolygonFillNonZero` not honored),
`drawEllipse`/`fillEllipse` (bounding-box semantics, independent x/y radii;
`fillEllipse`'s startAngle/endAngle are NOT honored - always fills the full
ellipse, true pie-slice clipping not implemented), `drawRoundRect`/
`fillRoundRect`. `examples/demo2/` is a static "kitchen sink" scene
exercising all of them at once, verified via the WebEmulator+Puppeteer
workflow - screenshot showed every shape correct on the first real attempt
except one bug, found and fixed the same way:

- **Bug found+fixed**: `pd_impl_drawEllipseArc`'s segment-count estimate used
  the *average* of rx/ry, which under-segments an elongated ellipse's
  tighter-curvature regions and produced a visibly dashed/gapped outline.
  Fixed by driving segment count off the *larger* radius instead (more
  segments than strictly needed elsewhere, but no gaps) - re-screenshotted,
  confirmed solid.
- **Fixed (session 3, 2026-08-20)**: the diagonal-thin-line dashing above was
  real, not this shim's bug, but got fixed here anyway - `pd_impl_drawLine`'s
  `width<=1` case no longer calls `draw_primitives.h`'s `draw_line()`; it now
  uses `pd_impl_drawThinLine()`, a pixel-stepped (DDA-style) line that draws
  one BIOS-white-pixel region per step instead of one rotozoomed stretched
  region for the whole line. Costs one GPU draw call per pixel of line
  *length* instead of one call total - fine for ordinary UI-scale lines,
  worth revisiting if a game draws many long thin diagonal lines every frame.
  **Verification methodology note, worth remembering**: the first re-check
  screenshot (via the original `screenshot_web.js`, an 800x600 viewport
  against a 640x360 canvas = a non-integer 1.25x scale) showed the SAME
  dashing before and after the fix, which looked like the fix had done
  nothing. Turned out to be a real confound: page.screenshot()'s
  non-integer-scaled output can itself alias a solid diagonal line into a
  false "dashed" look. Resolved by adding `scripts/canvas_clip_capture.js`,
  which sizes the Puppeteer viewport to the canvas's own backing resolution
  (640x360, confirmed 1:1 via `canvas.width`/`getBoundingClientRect()`) and
  clips the screenshot to exactly that box - at true native resolution, the
  original `draw_line()` was confirmed genuinely dashed and the fix was
  confirmed genuinely solid. **Any future thin-line/pixel-level visual
  verification should use `canvas_clip_capture.js`, not `screenshot_web.js`**
  - the latter is fine for "does this general shape look right" checks where
  a bit of scaling blur doesn't matter, but is provably misleading for
  anything judged pixel-by-pixel.

### playdate_json: real decoder + encoder, verified green (session 3)

`shim/pd_impl_json.h` - a hand-written recursive-descent decoder driving the
full callback struct (willDecodeSublist/shouldDecodeTableValueForKey/
didDecodeTableValue/shouldDecodeArrayValueAtIndex/didDecodeArrayValue/
didDecodeSublist/decodeError) plus a streaming encoder. Pure C logic, no
asset pipeline dependency - unlike bitmaps/fonts/sound, this subsystem could
be fully implemented and fully verified in one pass. `probes/p7_json/`
decodes a nested `{"name":...,"score":...,"items":[...],"nested":{...}}`
document and separately builds a nested table+array via the encoder,
asserting the decoded values AND a byte-exact compact-JSON encoder string,
green/red per CLAUDE.md's harness convention.

Two real bugs found and fixed via that probe (both via a red-screen debug
printout of the actual vs. expected output, not by code review):
1. **Encoder double-comma**: `startTable`/`startArray` were calling the same
   comma-insertion helper (`pd_impl_json_beforeMember`) that
   `addTableMember`/`addArrayMember` already call right before them,
   producing `"arr":,[1,2]` for any nested table/array value. Fixed by
   removing that call from `startTable`/`startArray` entirely - the
   preceding `addTableMember`/`addArrayMember` (or nothing, at the true
   document root) always already handled it.
2. **Decoder spurious root callback**: `decodeString`'s root-level dispatch
   unconditionally fired `didDecodeArrayValue(decoder, 0, value)` around the
   ENTIRE parsed document, even when the root was an object/array (whose
   children were already correctly notified while being parsed) - a 3-element
   root-level array under a table key showed up as 4 `didDecodeArrayValue`
   calls. Fixed by only taking that synthetic-root-callback path for an
   actually-bare scalar root; an object/array root now goes straight to
   `parseObject`/`parseArray` with no extra wrapper call.

Deliberate, documented scope limits (not bugs): no `\uXXXX` unicode escapes,
no `decoder->returnString` support (blocked by the same no-pointer-arithmetic
rule as `pd_api_file.h`'s `SDFile`), no output string escaping in the
encoder, `decoder->path` never populated, `decodeError` has no line-number
tracking. See `shim/pd_impl_json.h`'s own header comment for the full list.

Added a new verification tool this session: **`scripts/canvas_clip_capture.js`**
(sizes the Puppeteer viewport to the canvas's own backing resolution and
clips the screenshot to exactly that box) - use this, not `screenshot_web.js`,
for anything judged pixel-by-pixel; see the draw_line entry above for why.

### playdate_sprite: full lifecycle + AABB collision world, verified green (session 3)

`shim/pd_impl_sprite.h` - fixed-pool sprite storage (`PD_MAX_SPRITES`=128,
no malloc'd nodes), full lifecycle/bounds/appearance/z-order API, update+draw
dispatch, and a discrete-step collision world (see the file's own header
comment for exactly how it differs from the real API's implied continuous
swept-AABB, and which response types - slide/freeze share one path, overlap
is correct, bounce isn't implemented). Works TODAY for sprites using
`setDrawFunction` (the crisp-game-lib-style "draw custom shapes via
`playdate->graphics` inside the callback" pattern) even though bitmap-image
sprites don't render yet - `drawFunction` only needs the real graphics
primitives, which already exist. `probes/p8_sprite/`: a static "wall" sprite
and a "mover" sprite aimed straight through it via `moveWithCollisions`,
checking it stops short of the wall, reports the right `other` sprite, and
that `getPosition` reflects the resolved (not goal) position - plus an empty
`querySpritesAtPoint` sanity check. Two real bugs found and fixed here:

1. **Type mismatch**: `drawFunction` is typed `LCDSpriteDrawFunc*` =
   `void(LCDSprite*, PDRect*, PDRect*)` (pointers, per the by-value fix in
   `pd_api_sprite.h`) - `pd_impl_sprite_drawSprites` was calling it with the
   local `PDRect bounds` by value twice instead of `&bounds, &bounds`. Caught
   by review before it even reached the compiler (would have been a compile
   error - >1-word by-value argument - not a silent runtime bug).
2. **Tunneling in the slide-recovery path**: after the main stepped sweep
   found a blocked step, the "let the sprite keep sliding along the open
   axis" recovery originally re-tested only the *endpoint* of that axis
   (`isBlockedAt(sprite, goalX, lastSafeY)`). A mover aimed through a 50-unit
   wall from 100 units away landed exactly on `goalX` instead of stopping -
   the endpoint (well past the wall) genuinely doesn't overlap it, so the
   check said "clear" while the straight path there tunneled right through.
   Fixed by stepping along each axis the same way the main sweep already
   does, instead of checking only where the axis-only move would end up.

Deliberate scope limits (not bugs, see the file's header for the full list):
querySpritesAlongLine/querySpriteInfoAlongLine (ray queries) and
allOverlappingSprites not implemented; no stencil/clip-rect/dirty-rect
support; bounce response falls back to blocking like freeze/slide, no
velocity reflection.

### playdate_file: memcard-backed single-file save data, verified green with REAL persistence (session 3)

`shim/pd_impl_file.h` - open/read/write/seek/tell/close/flush all work for
real against Vircon32's one memory-card block, scoped down hard by hardware
reality: **the `path` argument is ignored** - every open() addresses the
SAME single virtual file regardless of name (see the file's own header for
why a real multi-file on-card filesystem is a much bigger separate design,
not attempted here). listfiles/stat/mkdir/unlink/rename have no possible
real implementation on this platform and always report failure.

`probes/p9_file/` writes an 11-word string plus a 300-word pattern (forcing
the buffer-growth path past the 256-word initial capacity), closes (flushes
to the card), reopens fresh, and `memcmp`s everything back plus a seek+reread
check - green with **real** memory-card persistence, not just in-RAM logic.

**Operational finding, worth remembering**: this needed the **native**
`Vircon32.exe`, not the WebEmulator - its own README states plainly "It
can't load or use any memory card." Getting the native emulator to actually
create the `.memc` file at all took a workaround: passing the ROM as an
absolute or any-subdirectory-containing path (`bin/probe.v32`,
`C:\...\probe.v32`) makes the emulator concatenate that whole path onto its
configured Cards folder (e.g. `...\Cards\C:/github/.../probe.v32` or
`...\Cards\bin/probe.v32`), which fails outright ("Cannot create memory card
file"). The fix: `cd` into the emulator's own directory (or a `bin/`
subfolder next to it) and run it with a **bare filename, no path component
at all** (`Vircon32.exe testcard.v32`, cwd already `.../Emulator/bin/`) -
only then does the `.memc` file get created next to the emulator cleanly.
Any future probe that needs real memcard read/write should follow this
pattern; `screenshot_web.js`/`canvas_clip_capture.js` remain the right tools
for anything that DOESN'T need actual card persistence, since they're far
faster to iterate with than screenshotting the native GUI window.

### Bitmaps: real ROM-baked textures, verified visually (session 3)

`shim/pd_impl_bitmap.h` - `loadBitmap`/`loadBitmapTable`/`drawBitmap`/
`tileBitmap`/`drawScaledBitmap`/`drawRotatedBitmap`/`copyBitmap`/`freeBitmap`
all work for real against build-time-baked textures. Modeled directly on the
`Texture` pattern in `C:\github\sokoban_vircon32\src\Texture.h` - a real,
shipped Vircon32 game - confirming `select_texture`+`select_region`+
`define_region_*`+`draw_region_*` is the right, proven approach.

**The central bridge, and why it exists**: real `loadBitmap(path)` is
runtime, dynamic-path; Vircon32 requires every texture baked into the ROM at
BUILD time (`png2vircon` + a `<texture>` entry in the rom-definition XML, in
declaration order = texture ID - confirmed against `sokoban_vircon32`'s own
`Make.bat`/`Vircoban.xml`). `pd_impl_gfx_registerBitmap()`/
`_registerBitmapTable()` - NOT part of the real PlaydateAPI - is what a game
must call once at startup per asset, giving the (textureID, region bounds)
that path was baked into; `loadBitmap()` then becomes a table lookup. This
is the permanent shape of bitmap loading on this platform, not a stub.

`probes/p10_bitmap/`: registered a build-time PNG (converted via
`png2vircon`, packed via a real `<texture>` XML entry - the full real
pipeline, not a shortcut), asserted `loadBitmap` bookkeeping (found/not-found,
correct dimensions, `copyBitmap` field fidelity), then visually confirmed via
`canvas_clip_capture.js` that plain/flipX/flipY/2x-scaled/45°-rotated all
draw at the correct position, size, and orientation - re-ran with a
deliberately asymmetric test image after the first (symmetric) one couldn't
actually prove flipX/flipY were doing anything.

One design point resolved along the way: `drawBitmap`'s flip uses a negative
`set_drawing_scale`, which flips AWAY from the region's hotspot (top-left, as
registered) rather than in place - without compensating the draw position by
`±width`/`±height` for a negative scale, a flipped bitmap's bounding box
shifts instead of just flipping in place. Handled proactively (not found via
a bug this time) based on the same hotspot-anchoring lesson from
`draw_primitives.h`'s line-drawing technique.

**NOT implemented** (a separate, larger problem - same root cause as
`getFrame`'s framebuffer-batching gap, see CLAUDE.md point 5):
`newBitmap()` returns a valid LCDBitmap (correct width/height) but with a
sentinel `textureID` meaning "not GPU-drawable" - Vircon32 has no opcode to
create or upload a texture at runtime, so a bitmap with no baked ROM asset
can only ever be drawn via the same slow per-pixel replay technique flagged
there. `getBitmapData`, `pushContext`/`popContext`, `setBitmapMask`,
`setColorToPattern`, `makeFontFromData`, `loadIntoBitmap`/`loadIntoBitmapTable`,
and text/font rendering all need that same writable-pixel-buffer foundation
and are equally out of scope for now.

### Sound: real SPU playback, verified green (session 3)

`shim/pd_impl_sound.h` - `AudioSample`/`SamplePlayer`/`FilePlayer` all work
for real over Vircon32's SPU (`audio.h`: `select_sound`/`select_channel`/
`play_sound` auto-finds a free hardware channel/`get_channel_state`/etc, 16
channels). Same asset-baking bridge as bitmaps: `pd_impl_snd_registerSound()`
(not part of the real API) maps a path to the sound ID a `wav2vircon`-built
`<sound>` XML entry was baked into, in declaration order. FilePlayer is
really just another sample player here - real FilePlayer's whole purpose is
STREAMING audio without fully loading it, and Vircon32 has no streaming
audio decode at all, so there's no meaningful platform difference between
the two APIs; both are thin wrappers over the same channel playback,
kept as separate (small amount of duplicated) code because their real
signatures diverge (`loadIntoPlayer` takes a path directly, no separate
`AudioSample`).

`probes/p11_sound/`: a real WAV (generated via .NET `System.IO.BinaryWriter`
since none existed in the environment) run through the real `wav2vircon` and
packed via a real `<sound>` XML entry, then asserts the actual state-machine
contract against real SPU hardware queries - load/not-found, `play()`
returns success and `isPlaying()` flips true, volume/rate set+get round-trip
correctly, `stop()` flips `isPlaying()` back to false - for both
SamplePlayer and FilePlayer. Green on the first attempt.

Known simplifications (documented in the file's own header): Vircon32
channels have one volume register, not separate L/R (stored both, applies
the average to hardware); `repeat` convention is a best-guess interpretation
(`<=0` loops forever, `>=1` plays once) not verified against Panic's actual
docs; `setPlayRange`/`setLoopRange` set the underlying SOUND's loop points
(shared by every player of that sample - the only loop-point control
Vircon32 exposes) rather than a true independent per-player range;
`getLength` always returns 0.0 (no duration query exists); no finish/loop
callbacks, fadeVolume, MP3 streaming, or generic `playdate_sound_source`.

### pd_impl_all.h: one-call wiring for every real subsystem (session 3)

`shim/pd_impl_all.h` includes every `pd_impl_*.h` and provides
`pd_impl_init_all(PlaydateAPI*)`, calling each subsystem's own `_init()` in
one shot. `probes/p12_all/` compiles the full combination clean (no
macro/symbol collisions across six previously-separately-tested shim files)
and confirmed via `canvas_clip_capture.js`.

**Real trap found and worth remembering, in the test probe, not the shim**:
first attempt hard-faulted at runtime ("Invalid memory read", IP traced via
`-g program` debug symbols per VIRCON32_C_DIALECT.md §17.4's technique into
`malloc()`'s free-list walk). Root cause: `PlaydateAPI` has NESTED subsystem
structs - `playdate_sound` itself contains further pointers to
`playdate_sound_sample`/`_sampleplayer`/`_fileplayer` (pd_api_sound.h) - and
the probe allocated/wired `playdate_sound g_snd` but never allocated the
THREE sub-structs `g_snd.sample`/`.sampleplayer`/`.fileplayer` pointed at
before calling `pd_impl_sound_init()`, which unconditionally writes function
pointers through those still-garbage pointers. **Any caller of
`pd_impl_sound_init()` (or `pd_impl_init_all()`) must allocate and wire
`playdate_sound_sample`/`playdate_sound_sampleplayer`/
`playdate_sound_fileplayer` globals FIRST** - `playdate_graphics`/
`playdate_sprite`/etc. are flat by comparison and don't have this trap, only
`playdate_sound`'s nesting does. Fixed by allocating the three missing
globals in the probe; re-ran green. Worth a compile-time or init-time NULL
check in a future pass so this fails loudly instead of corrupting memory.

### Text rendering: real, via the BIOS font, verified green (session 4)

`shim/pd_impl_text.h` - `loadFont`/`setFont`/`drawText`/`getTextWidth`/
`getFontHeight`/`setTextTracking`/`setTextLeading`/`drawTextInRect`
(word/character/clip wrapping)/`getTextHeightForMaxWidth` all work for real,
built entirely on the Vircon32 BIOS's own built-in font (`video.h`'s
`print_at` machinery - `select_texture(-1)` + region IDs equal to character
codes). **Scope decision**: this shim has exactly ONE font (the BIOS's
fixed-width bitmap font) - `loadFont(path)` always returns it regardless of
path. A real Playdate `.fnt`-parsing, per-glyph-atlas pipeline (mirroring
`pd_impl_bitmap.h`'s asset-registration bridge) is a genuinely separate,
larger project, not attempted here - what this DOES give a real game today
is working, correctly-positioned/wrapped/tracked on-screen text immediately,
with wrong-looking (BIOS-font, not Playdate-font) glyphs.

`probes/p13_text/`: asserted `getTextWidth`/`getFontHeight` against the
BIOS font's known fixed metrics and that a wrapped paragraph produces more
than one line, then visually confirmed plain text, `\n`-separated multi-line
text, and `drawTextInRect`'s word-wrapping (a 5-line paragraph wrapped
exactly where hand-traced expected). One real bug found and fixed via
bisection - not a crash, worse: **a silent infinite loop, no error screen at
all**, just a frame that stops advancing forever. `pd_impl_text_layout`
(shared by `drawTextInRect`/`getTextHeightForMaxWidth`) resets its loop index
back to the last break point after each line; at exactly `i == len` (the
final "flush the last line" iteration), that reset landed back on `i == len`
again, which still satisfies `i <= len` - the empty last line re-triggers
forever, `lineCount` climbing unbounded. Found by bisecting a hung probe down
to the one new function, then hand-tracing it against the real paragraph
text word-by-word to find exactly where the reset stopped making forward
progress. Fixed with an explicit `break` once the end-of-string flush has
run - there's nothing left to process after it, so don't loop back at all.
**Worth remembering for future work**: this class of bug (CPU spins forever,
canvas just stops updating, no error screen, no DebugLog exception) is far
less obvious to spot than a hardware fault - if a probe screenshot ever shows
"nothing changed from the last known-good frame" rather than an error
screen, suspect a hung loop before assuming the wait was just too short.

### Raw framebuffer (getFrame/display): real, run-length-batched, verified visually (session 4)

`shim/pd_impl_framebuffer.h` - `getFrame`/`getDisplayFrame`/`markUpdatedRows`/
`display` all work for real: an actual in-RAM 1bpp buffer
(`LCD_ROWSIZE`x`LCD_ROWS` words) a game can read and write directly, exactly
like real Playdate's raw framebuffer contract - PRESENTED by scanning it and
replaying it onto the GPU as run-length-batched filled rects
(`draw_primitives.h`'s technique), not one draw call per pixel. This is the
"getFrame/framebuffer-batching problem" flagged as unsolved throughout this
file since session 2 (CLAUDE.md point 5) - now real.

Bit convention is this shim's own choice (documented in the file, not
verified against Panic's real hardware docs): bit 1 = white, bit 0 = black,
MSB-first per word. `getFrame`/`getDisplayFrame` return the SAME buffer
(a documented single-buffer simplification vs. real Playdate's
draw/display distinction). Presentation only runs if a game actually calls
`getFrame`/`getDisplayFrame` at least once (`g_pd_frameBufferInUse`), so
games that never touch the raw buffer pay nothing for this - driven by
**`pd_impl_runFrame_all()`** (not `pd_impl_runFrame()`, which doesn't know
about the framebuffer at all), which reimplements the frame body with the
present step correctly placed BEFORE `end_frame()`'s vsync wait rather than
composing the two calls naively after it (getting that ordering wrong would
render every framebuffer update one frame late).

`probes/p14_framebuffer/`: filled the buffer white via direct `memset`, drew
a solid 90x90 black rect (few long runs/row - the common case) and a 30x30
checkerboard patch (many short runs/row - the pathological case) via raw bit
manipulation only, no drawing primitives at all, then visually confirmed both
render correctly in one screenshot. Correct positioning, correct color in
both the sparse- and dense-run regimes.

**Still NOT implemented, and a genuinely different, further problem**:
`pushContext`/`popContext` (redirecting the vector-primitive drawing
functions - `pd_impl.h`/`pd_impl_bitmap.h`/`pd_impl_text.h` - to render into
an arbitrary off-screen `LCDBitmap` instead of the screen) would need every
one of those functions to support a "current render target" abstraction,
and `LCDBitmap` itself would need a variant that can hold a raw pixel buffer
(pd_impl_bitmap.h's `LCDBitmap` only wraps ROM textures) - a real, separate
extension, not attempted this session. `copyFrameBufferBitmap`/
`getDisplayBufferBitmap`/`getDebugBitmap` need that same missing
"LCDBitmap wrapping a pixel buffer" capability and are equally out of scope.

### pushContext/popContext: real off-screen rendering, verified (session 5)

`shim/pd_impl_context.h` - `LCDBitmap` (`pd_impl_bitmap.h`) now has a real
pixel-buffer variant (`newBitmap()` allocates one; same bit convention as
`pd_impl_framebuffer.h`), and `pushContext`/`popContext` redirect a
DELIBERATELY SCOPED subset of drawing into it: `clear`/`setPixel`/`fillRect`/
`drawRect`/`fillTriangle`/`fillEllipse` get REAL software rendering (their
own duplicated scanline logic, plotting bits instead of issuing GPU calls);
everything else that can't be composited into a CPU-side buffer on this GPU
(`drawLine`/`fillPolygon`/`drawEllipse` outline/`drawRoundRect`/
`fillRoundRect`/`drawBitmap`+variants/`drawText`+`drawTextInRect`) becomes a
SAFE NO-OP while a context is active, instead of the correctness hazard of
silently drawing to the live screen (see the file's own header for why
"do nothing" is the right failure mode here, not a shortcut). A pixel-buffer
bitmap drawn via `drawBitmap` replays through the same run-length-batched
technique as the framebuffer, including flip.

`probes/p15_context/`: pre-rendered an icon (black square + white circle
"hole", via `fillRect`+`fillEllipse` while pushed) into a `newBitmap()`,
drew it to the screen with `drawBitmap` (plain and flipped), confirmed
normal on-screen drawing is unaffected, and confirmed a `drawLine` call made
WHILE the context was active correctly produced NO visible line anywhere -
the safety guarantee, not just the happy path. Green/visually correct on
the first real attempt.

### Multi-file save storage (session 5)

`shim/pd_impl_file.h` was rewritten from a single-virtual-file design to a
real on-card directory of up to `PD_FILE_MAX_NAMED_FILES` independently
named files (name+used-flag+length persisted on the card itself, so names
survive power cycles) - open/read/write/close/flush/stat/unlink/rename/
listfiles all address files BY NAME now. `probes/p16_multifile/` (native
emulator, real memcard persistence, same bare-filename workaround as
`probes/p9_file/`) wrote two differently-named files, confirmed neither
aliased the other, then exercised stat/listfiles(=2)/rename/unlink against
the real on-card directory. Green on the first real attempt.

### The rest of playdate_sys (session 5)

Discovered that `pd_impl.h` had only ever wired `getButtonState`/
`setUpdateCallback` - every other `playdate_sys` field was still a live
NULL-pointer trap. `shim/pd_impl_sys_extra.h` closes essentially all of it:
real time (`getCurrentTimeMilliseconds`/`getElapsedTime`/
`getSecondsSinceEpoch`/`convertEpochToDateTime`/`convertDateTimeToEpoch`, all
built on `time.h`'s actual frame counter and RTC), real `delay` (`time.h`'s
`sleep`), a real in-RAM menu-item store (no on-console menu UI exists to
show them in, but add/get/set/remove all work), a real per-frame-polled
button callback, and `realloc` wired directly to `misc.h`'s own `realloc`
(identical contract). Everything Vircon32 genuinely has no hardware for
(crank, accelerometer, battery, timezone) gets safe, documented, non-crashing
defaults instead of a NULL trap - see the file's own header for the full
list and reasoning per field.

**Real bug found and fixed** (`probes/p17_sysextra/`, a date/time round-trip
and menu-item test): `convertDateTimeToEpoch`/`convertEpochToDateTime` came
back one day off (2024-06-15 round-tripped to 2024-06-16). Root cause: the
encoder approximated leap days as `years / 4`, which has no idea year 2000
should be EXCLUDED from that count by this platform's own simplified
`(%4==0)&&(%100!=0)` leap rule (matches `time.h`'s own `translate_date`) -
the decoder's exact year-by-year loop correctly excludes 2000, so the two
silently disagreed by exactly one day for any range spanning a century
boundary. Fixed by making the encoder walk year-by-year with the identical
check the decoder already uses, so they can't diverge again by construction.

### Smaller sprite/bitmap gaps closed (session 5)

`pd_impl_sprite.h` gained `allOverlappingSprites` and real
`querySpritesAlongLine`/`querySpriteInfoAlongLine` - the latter two via an
actual Liang-Barsky line-vs-AABB clip (exact `ti1`/`ti2` entry/exit
fractions), not a stepped approximation. `pd_impl_bitmap.h` gained
`getBitmapPixel` and `checkMaskCollision` - a REAL per-pixel test when both
bitmaps have CPU-readable pixel data (pixel-buffer bitmaps), falling back to
a bounding-box-only test (still strictly better than the old "always
returns 0") when either is a ROM texture, since a GPU texture's pixels can't
be read back on this hardware at all.

### Font-atlas pipeline, bitmap mask/rotation/dynamic-table, clip-rect + stencil (session 6)

Closed the three remaining gaps named explicitly by the user ("the .fnt
glyph-atlas pipeline, bitmap-mask/rotation corners, and stencil/clip-rect"),
same incremental verify-as-you-go standard as every prior session.

**Font atlas** (`shim/pd_impl_text.h`, fully rewritten): `LCDFont` gained
`isCustom`/`textureID`/`firstRegionID`/`firstChar`/`numChars`/`cellWidth`/
`cellHeight`/`glyphWidths`. `pd_impl_gfx_registerFont()` (NOT part of the
real API, same asset-registration-bridge pattern as bitmaps/sounds) bakes a
build-time glyph-strip texture (`define_region_matrix`, one region per
glyph) and an ASCII range to a path string; `loadFont(path)` becomes a table
lookup, falling back to the BIOS font (not NULL) on no match so existing
BIOS-font call sites keep working unchanged. `glyphWidths`, if given, makes
the font genuinely proportional (`getTextWidth` sums real per-glyph widths,
not `len * uniformWidth` - that formula was also just wrong for multi-line
text, not understanding `'\n'` at all; fixed to return the widest line).
Deliberately did NOT attempt to parse Panic's real proprietary `.fnt`/`.pft`
binary format (undocumented in available reference material) - this is a
fresh, real glyph-atlas system using the proven bridge pattern, not a
`.fnt` parser; matching real Playdate glyph shapes is a separate future
project (making a glyph-atlas PNG that LOOKS like Panic's font).

**Bitmap mask/rotation/dynamic tables** (`shim/pd_impl_bitmap.h`):
`LCDBitmap` gained a `mask` field (another pixel-buffer bitmap, bit
1=visible/0=transparent, same convention proven by session 5's framebuffer
work); `setBitmapMask`/`getBitmapMask` are real, and
`pd_impl_gfx_drawPixelBufferBitmap`'s run-length scan is now mask-aware
(extends runs by matching mask+color state together, skips drawing entirely
for masked-out runs - only costs anything when a mask is actually set).
`rotatedBitmap` does REAL nearest-neighbor rotation (inverse-transform each
dest pixel back to source space) for pixel-buffer sources; for ROM-texture
sources (no CPU-readable pixels on this GPU) it returns a correctly-sized
blank bitmap instead of guessing. `newBitmapTable`/`loadIntoBitmap`/
`loadIntoBitmapTable` are real; a dynamic table's frames are independently
malloc'd pixel-buffer bitmaps, each fully drawable/writable via pushContext.
Only `setColorToPattern` remains unwired (no `LCDPattern` support anywhere
in this shim).

**Clip rect + stencil** (`shim/pd_impl_context.h`, extended; `shim/
pd_impl_sprite.h`, extended): no scissor or stencil hardware exists on this
GPU, so both are real software state. Unified through one new low-level
`pd_impl_ctx_hspan(x1,x2,y,color)` that every rect-decomposable primitive
(`fillRect`/`drawRect`/`fillTriangle`/`fillEllipse`/`setPixel`/`clear`) now
routes through - clips against the clip rect, breaks the span into
stencil-bit sub-runs where the stencil toggles (same technique as the
bitmap mask work above), and dispatches to the GPU (screen) or the current
pushContext target, so clip/stencil/context-target can't drift out of sync
across three separately-maintained paths. This ALSO unified fillTriangle's
previously-separate GPU/software implementations into one shared one - a
side benefit of centralizing the dispatch, not a goal going in. Everything
else (lines, polygons, ellipse/roundRect outlines, bitmaps, text) gets a
cheap bounding-box REJECT instead (skip the whole draw if it can't possibly
touch the clip rect) rather than pixel-exact clipping - documented as a
real, bounded simplification, not silently missing.

Sprite-level `setClipRect`/`clearClipRect`/`setClipRectsInRange`/
`clearClipRectsInRange`/`setStencil`/`setStencilImage` are also real,
applied around that one sprite's `drawFunction` call in `drawSprites()`.
Since `pd_impl_sprite.h` can't cleanly `#include` the much larger
`pd_impl_context.h` (one-way dependency for two functions, and `pd_impl_all.h`
already controls init order), the two files are connected via a small
function-pointer hook pair (`pd_impl_sprite_setClipHooks`/
`_setStencilHooks`), wired by `pd_impl_all.h` after both `pd_impl_context_init`
and `pd_impl_sprite_init` have run. Known simplification: a sprite's clip
rect/stencil REPLACES (doesn't compose with) whatever the game may have set
at the `playdate->graphics` level for the duration of that sprite's draw
call, then is cleared rather than saved/restored - accepted since mixing
global and per-sprite clipping in the same frame is an unusual combination.
`setStencilPattern`/`clearStencil` remain unwired (same raw-`uint8_t`-
pattern/no-`LCDPattern`-support gap as `setColorToPattern` above).

**Two real bugs found and fixed, both via `probes/p18_fonts_bitmaps/`'s
screenshot, not code review**: `pd_impl_gfx_drawText`/`drawTextInRect` were
unconditionally forcing `set_multiply_color(color_black)` before dispatching
to either font path - correct for the BIOS font (whose regions are
white/alpha masks that NEED a black tint to become visible ink) but wrong
for a custom glyph atlas texture that already holds real black/white pixel
content: forcing black tint blackened every white pixel in each glyph cell
too, so all 4 test glyphs (narrow bar/wide block/diagonal stripe/hollow box)
rendered as one undifferentiated solid black blob. Fixed by moving the tint
choice into the two font-path functions themselves (black in the BIOS
branch of `pd_impl_text_printLen`, white/identity at the top of
`pd_impl_text_printLenCustom`) instead of forcing it from the caller.
Investigating that led straight to a second, previously-latent copy of the
same bug class: `pd_impl_gfx_drawBitmap`/`drawScaledBitmap`/
`drawRotatedBitmap`'s ROM-texture paths never called `set_multiply_color` at
all, silently inheriting whatever tint a preceding shape-draw call left
behind - `probes/p10_bitmap` never caught it only because nothing drew a
non-white shape immediately before its bitmap draws. Fixed proactively (not
from a failing probe this time) by adding an explicit
`set_multiply_color(color_white)` to all three, since a ROM texture region
always holds real pixel content and must draw untinted.

Verified via two new probes plus a full regression sweep:
- `probes/p18_fonts_bitmaps/` - registers a 4-glyph proportional font
  (widths 4/7/8/8) on a build-time glyph-strip texture, asserts
  `getFontHeight`/`getTextWidth` (including a tracking case), builds a
  circular bitmap mask via `pushContext`+`fillEllipse` and confirms
  `setBitmapMask`/`getBitmapMask` round-trip, rotates an asymmetric
  (half-black) pixel-buffer bitmap 90°, and builds a 2-frame dynamic
  `newBitmapTable` with independently-drawn content per frame - then
  visually confirms all of it via `canvas_clip_capture.js`: the four glyphs
  render as four genuinely distinct shapes (this is what caught the tint
  bug above - the first screenshot showed one solid black blob instead),
  the mask shows a white circle on black with the surrounding page-white
  correctly untouched, the rotated bitmap shows the black half moved from
  vertical to horizontal, and the two table frames render independently
  (solid black vs. white+outline).
- `probes/p19_clip_stencil/` - a graphics-level clip rect cutting a
  100x80 fillRect down to a clean 60x60 window, a graphics-level stencil
  turning a 64x64 fillRect into a genuine checkerboard, a sprite WITHOUT a
  clip rect drawing its full 60x60 (deliberately ignoring its own declared
  bounds in the drawFunction, so only a real clip mechanism could contain
  it) next to a sprite WITH one correctly cut to a 30x30 window, and a
  sprite-level stencil producing the same checkerboard as the graphics-level
  one - all five shapes correct on the first real screenshot, no bugs found
  in the clip/stencil code itself.
- Full regression sweep after both fixes: every existing probe (`p2`
  through `p17`) plus both `examples/demoN` recompiled clean;
  `probes/p13_text` (BIOS font) and `probes/p10_bitmap` (ROM-texture
  bitmaps) re-screenshotted via `canvas_clip_capture.js` and confirmed
  pixel-identical to their previously-verified output - the multiply-color
  fixes are additive-safe, not just "didn't fail to compile."

### What's left, and why it's actually fine to leave it

- **A real Playdate-glyph-matching font pipeline**
  (`getFontPage`/`getPageGlyph`/`getGlyphKerning`/`makeFontFromData`) -
  session 6 built a genuine, working, proportional glyph-atlas font system
  (`pd_impl_gfx_registerFont`, see above), but it doesn't parse Panic's real
  `.fnt`/`.pft` binary format, so it can't automatically make an existing
  Playdate game's own font assets look right - a game would need a
  hand-made glyph-atlas PNG in this shim's own layout instead.
- **`setColorToPattern`/`setStencilPattern`/`clearStencil`** - no
  `LCDPattern` (raw 8x8 `uint8_t` bit pattern) support anywhere in this
  shim; `setStencil`/`setStencilImage` (a full bitmap as the stencil) ARE
  real (session 6) and cover the same practical use case.
- **PDSynth and everything procedural-audio** (LFO/envelope/effects/
  sequence/track/instrument) - placeholder-only in `pd_api_sound.h` by
  deliberate scope decision. Worth noting explicitly: these are EMPTY
  placeholder structs (`{ int placeholder; }`) with no function-pointer
  fields at all, so a game that tries to use them gets a COMPILE error
  ("field does not exist"), not a runtime NULL-pointer crash - already the
  safest possible failure mode for a feature this hardware has no DSP
  capability to back for real, so there's nothing further to "make safe"
  here short of building real synthesis, which the hardware can't do.
- **lua, scoreboards, network** - same reasoning as PDSynth: empty
  placeholder structs, compile-time-safe by construction, out of scope by
  design since day one (no Lua VM, no network hardware/emulation at all on
  this platform, nothing a software update to this shim could add).

### First real game ported and running: Waternet (session 7)

`games/waternet/` — a full port of the real, previously-unmodified
[waternet_playdate](https://github.com/joyrider3774/waternet_playdate) source
(~4000 lines, 16 `.c` files, 28 baked textures, 10 baked sounds), the first
actual game (not a probe/demo) built on this shim. **Verified working
end-to-end**: title screen → game-mode menu → real puzzle gameplay
(level/moves counter, cursor, pipe-tile board rendering), via the
WebEmulator+Puppeteer workflow — see `games/waternet/README.md` for the full
write-up and its own screenshots.

This is the first real-world stress test of every architectural claim this
file has made since day one, and the result is reassuring: **no by-value
struct or varargs call-site rewrites were needed at all** (this game happens
to use neither `PDRect`/`LCDRect` by value nor `%`-format logging in any
load-bearing way) - the actual porting effort was almost entirely dialect
syntax differences (see the README: `unsigned` doesn't exist at all,
array-declaration order, no repeated-`*` multi-declarators, no `f`/`u`
literal suffixes, no `<angle-bracket>` includes, mandatory `&function` for
callbacks, `const` can't cross into this shim's non-const function-pointer
types, no `memmove`) plus **three real bugs/gaps this session found and
fixed, none of them this game's fault**:

1. **`playdate->graphics->setDrawOffset` was a live NULL-pointer trap** -
   declared in `pd_api_gfx.h`'s full ABI shape since the original
   breadth-first pass, never actually wired to an implementation by any
   `pd_impl_*_init()`. Fixed for real in `shim/pd_impl.h`: folded the new
   `g_pd_drawOffsetX/Y` state straight into the existing
   `PD_SCREEN_OFFSET_X/Y` macros every single primitive/bitmap/text draw
   call already computes its Vircon32 screen position through - one small
   change, every existing draw call picks it up automatically.
2. **`playdate->sound->fileplayer->setStopOnUnderrun` was the same class of
   gap** - explicitly commented "NOT wired" in `pd_impl_sound.h`, called
   unconditionally by this game for every `FilePlayer` it creates. Fixed
   with a real (correctly-a-no-op - Vircon32 has no streaming audio to
   underrun at all) wired implementation.
3. **`playdate->graphics->setDrawMode` was the same class of gap, found
   LATER, after the game was already confirmed running end-to-end** -
   pressing A repeatedly through a full Help-screen cycle (untested by the
   first pass, since initial verification only exercised Start -> gameplay)
   hung the CPU every time, matching the user's own real-device report of
   "CPU halted" appearing after navigating help screens. Bisected by
   byte-hashing consecutive screenshots (confirming a genuinely stuck frame,
   not a slow one) to `cursor.c`'s `drawCursors()` calling
   `pd->graphics->setDrawMode(kDrawModeBlackTransparent)` - declared in
   `pd_api_gfx.h`'s struct since the original full-ABI pass, never wired by
   any `pd_impl_*_init()` (only the unrelated *sprite*-level `setDrawMode`
   was ever wired). **Worth remembering**: this one surfaced much later than
   `setDrawOffset`/`setStopOnUnderrun` specifically because an uninitialized
   global function pointer here reads as address 0 - a valid-looking
   address on this platform, not NULL - so calling through it executes
   whatever data happens to currently sit there as if it were code; the
   outcome depends on unrelated program state at call time, not a
   deterministic "first call always crashes." That's consistent with what
   was observed: the cursor icon rendered fine on earlier help screens and
   only hung on a later one. **A live NULL-function-pointer trap on this
   platform can pass initial testing and still bite later** - it is NOT
   safe to conclude a subsystem's wiring is complete just because a first
   pass of gameplay didn't crash. Fixed with real state storage (returns
   the true previous mode, matching the real API's contract) but the mode
   is not actually applied to draws (ROM-texture bitmaps have no
   CPU-readable pixels to recolor per-mode on this GPU - a real fix needs
   the same foundation as `pd_impl_context.h`'s clip/stencil work).
   Prompted a systematic audit of all three subsystems this bug had now
   appeared in (diffing each subsystem's declared struct fields against
   what's actually wired) - found 9 more unwired `playdate_graphics` fields
   and ~35 more unwired sprite/sound ones. None were called anywhere in
   waternet's source (confirmed by grep, not assumed), but rather than leave
   them as landmines for the next game, **every one of them was wired** in
   the same session - see "Every declared API field now wired" below.
4. **A genuine compiler/codegen limitation, not an application bug**: a
   `switch` statement with ~25+ case labels, reached through a function
   pointer registered via `setUpdateCallback` and actually driven by the
   per-frame update loop, reliably halts the CPU at runtime with no compile
   error and no diagnostic - confirmed "CPU halted" in the native emulator,
   a silent stuck-black-screen in the WebEmulator. Found via an extensive
   bisection (documented in full in `games/waternet/README.md`): isolated
   test builds ranging from a handful of globals up to the full 171-global
   amalgamation, narrowing from "the whole game hangs" down to "specifically
   `mainLoop`'s switch, specifically once wired through `setUpdateCallback`,
   specifically once actually called" - trimming that one switch to 2 cases
   fixed it; an isolated 28-case switch of the same shape, never wired
   through a callback, did NOT reproduce it standalone, so the root cause is
   pinned to that combination, not further isolated to an exact compiler
   internals explanation. **Practical fix, not a root-cause fix**: rewrote
   every switch statement over about a dozen cases in this game's source
   (`mainLoop`'s 28-case gamestate dispatch, `rotateBlock`'s 49-case tile
   table, `setBlockTilesAsBackground`'s 23-case skin dispatch,
   `printMessage`'s 12-case glyph mapping) to if/else-if chains - same
   behavior, avoids the trigger. **Worth remembering for any future port**:
   if a game hangs/halts with zero diagnostic output the moment its real
   per-frame update callback starts running (not before), and bisecting
   inward keeps landing on "it's fine until this exact function is actually
   reachable through the callback", suspect a large switch statement before
   assuming a logic bug - this is now a confirmed, reproducible platform
   trap, not a one-off.

Also fixed along the way, general shim improvements (not waternet-specific):
`pd_impl_gfx_registerBitmapTable()` was hardcoded to a horizontal single-row
strip (`columns=count, rows=1`) - generalized to take real `columns`/`rows`
grid dimensions, because Vircon32's 1024x1024 max texture size can't hold a
real Playdate image-table's native tall single-column layout once frame
counts get large (waternet's 24 skin tables are 128 frames each - natively
24x3072, needed reflowing into a 16x8 grid at build time to fit at all).
`pd_impl_display.h` is new (a full previous gap - `playdate_display` had a
struct shape but zero implementation of any kind), covering `getWidth`/
`getHeight`/`setRefreshRate`/`getRefreshRate`/`getFPS` for real and
`setInverted`/`setScale`/`setMosaic`/`setFlipped`/`setOffset` as documented
no-ops - guarded (`if (api->display == NULL) return;`) so it doesn't break
the several existing probes/demos that predate it and don't allocate a
`playdate_display` struct.

### Every declared API field now wired (session 7, follow-up)

Directly following the `setDrawMode` bug above, the user asked for the rest
of that audit's findings to be wired in too, not just documented as scope
gaps. Done - a repeat of the same `grep -oE` field-list-diff audit now
shows **zero** unwired fields across `playdate_graphics`, `playdate_sprite`,
and every `playdate_sound_*` struct (`source`/`fileplayer`/`sample`/
`sampleplayer`/`channel`/the root `playdate_sound` itself). Every field is
either a real implementation or an explicit, documented safe no-op/stub -
none are a live NULL-pointer trap anymore, regardless of whether any
current probe or game happens to call them.

**Real, not just safe:**
- `copyFrameBufferBitmap`/`getDisplayBufferBitmap`/`getDebugBitmap`
  (`pd_impl_framebuffer.h`) - the file's own header comment previously said
  these needed "an LCDBitmap variant that wraps a raw pixel buffer", which
  was stale: session 5's pushContext work already gave `newBitmap()` a real
  pixel-buffer variant. All three now do a real per-pixel copy from
  `g_pd_frameBuffer` into a fresh pixel-buffer `LCDBitmap` (a plain memcpy
  would be wrong - the two buffers have different row strides).
- `playdate_sprite`'s `clearStencil` - trivial once per-sprite stencil
  storage existed (session 6): just `setStencil(sprite, NULL)`.
- `fileplayer->fadeVolume` - sets the target volume immediately rather than
  actually fading over the requested duration (no per-frame fade-stepping
  infrastructure exists), but that's a closer match to real behavior than a
  pure no-op: a game polling `getVolume` afterward sees the correct end state.
- `sample->loadIntoSample` - identical bridge lookup to the already-real
  `load()`, just filling an existing `AudioSample` instead of allocating one.
- `playdate_sound_channel`'s `setVolume`/`getVolume`/`setPan` store real
  state (round-trips what was set) even though Vircon32 has no channel-group
  mixing stage to actually apply it to - FilePlayer/SamplePlayer's own
  per-instance volume is the only real mixing control this hardware exposes.
- `getDefaultChannel` returns a real, distinct `SoundChannel` instance
  (`g_pd_defaultChannel`), not NULL - a game checking "is there a default
  channel" gets a truthful answer even though the channel itself can't
  really do anything.

**New nested-pointer-allocation contract, soft-guarded**:
`playdate_sound_channel`/`playdate_sound_source` are real (non-placeholder)
structs with real function-pointer fields, but - like `sample`/
`sampleplayer`/`fileplayer` before them - a caller must allocate them
(`playdate_sound_channel g_channel; g_snd.channel = &g_channel;`, same for
`source`) before `pd_impl_sound_init()` will wire their *internal*
functions. Unlike sample/sampleplayer/fileplayer's hard `exit()` guard
(CLAUDE.md's original nested-pointer-trap lesson), this one is a soft skip
(`if (api->sound->channel != NULL) { ... }`) - because unlike those three,
no existing probe or game allocates channel/source yet, so a hard
requirement would break every current caller for a subsystem nothing yet
needs. The *top-level* `playdate_sound` fields (`addChannel`/`addSource`/
`getCurrentTime`/`getDefaultChannel`/`getError`/`getHeadphoneState`/
`removeChannel`/`removeSource`/`setMicCallback`/`setOutputsActive`) live
directly on `api->sound` itself, which every caller already allocates, so
those needed no guard and are wired unconditionally. Verified with a
throwaway probe that allocates both `playdate_sound_channel` and
`playdate_sound_source`, calls `getDefaultChannel()` → `setVolume(0.5)` →
`getVolume()`, and confirms the round-trip - green on the first attempt.

**Everything else is a safe, explicitly-commented no-op** because a real
implementation would need capability this hardware genuinely doesn't have:
`setColorToPattern`/`setStencilPattern` (no `LCDPattern` support anywhere in
this shim, a limitation documented since session 6), `setLineCapStyle` (line
drawing has no join/cap modeling at all), `getFontPage`/`getPageGlyph`/
`getGlyphKerning`/`makeFontFromData` (same "one BIOS font or one registered
glyph-atlas, no real Playdate `.fnt` parsing" scope as `pd_impl_text.h`
already had), `setTilemap`/`getTilemap` (tilemap is out of scope by design,
matches `pd_api_gfx.h`'s own placeholder `playdate_tilemap`),
`setAlwaysRedraw`/`addDirtyRect` (no dirty-rect tracking exists - sprites
already unconditionally redraw, so "always redraw" has nothing left to
change), `newSampleBuffer`/`newSampleFromData`/`getData`/`decompress` (every
real `AudioSample` here is a build-time-baked SPU sound ID with no
CPU-readable PCM buffer behind it - the audio equivalent of a ROM-texture
bitmap's "can't read GPU texture pixels back" limitation), `didUnderrun`
(no streaming decode to underrun), `setBufferLength` (no app-managed ring
buffer exists to size), the generic `SoundSource` vtable (nothing in this
shim's architecture ever hands out a real `SoundSource*` - games call
FilePlayer/SamplePlayer's own concrete functions directly), and
`setMicCallback`/`getHeadphoneState`/`setOutputsActive` (no mic input or
headphone-jack-detection hardware exists on this platform at all).
`setFinishCallback`/`setLoopCallback` (FilePlayer, SamplePlayer, and the
generic source) are a middle case worth calling out specifically: they
genuinely **store** the callback/userdata now (not silently dropped), but
never **invoke** it - that needs a per-frame poll detecting "this channel
was playing last frame and isn't now" for every live player, which needs a
player registry this shim doesn't keep (players are individually malloc'd,
not pooled/tracked the way `LCDSprite` is). A future pass wanting real
finish/loop callbacks should add that registry plus a
`pd_impl_snd_pollCallbacks()` driven from `pd_impl_runFrame_all()` - the
same pattern `pd_impl_sys_extra.h`'s button callback polling already uses.

Full regression sweep (every probe, both demos, waternet itself) recompiled
clean and waternet still runs correctly end-to-end after this pass - none
of it changed any *existing* behavior, only added missing ones.

### setRefreshRate is now really enforced (session 7, follow-up)

The wiring pass above still left `setRefreshRate` as bookkeeping-only
(stored/returned faithfully, but `pd_impl_runFrame_all()` always ran the
update callback every real Vircon32 frame regardless). The user asked for
it to actually throttle the main loop to the requested rate - now it does.

`pd_impl_display.h` gained `pd_impl_disp_shouldRunFrame()`: a Bresenham-style
accumulator (`g_pd_display_frameAccum += g_pd_display_refreshRate` each real
frame; fires - and subtracts `time.h`'s `frames_per_second`, 60 - once the
accumulator reaches it) so a requested rate that doesn't evenly divide 60
(e.g. 40) still averages out to the correct rate over time instead of
drifting, rather than a naive frame-count modulus. `pd_impl_all.h`'s
`pd_impl_runFrame_all()` now gates the button-callback poll, the update
callback, AND the framebuffer present behind this check together - but
**`end_frame()` itself still runs unconditionally every real frame**, so
Vircon32's own vsync pacing is untouched; only the game's own update cadence
slows down, matching real hardware's "the display keeps refreshing, the app
just isn't called as often" behavior rather than slowing the whole VM down.
`getFPS()` was updated to match - it now returns the real achieved rate
(`g_pd_display_refreshRate`, since this shim never models Vircon32 falling
short of its native 60Hz) instead of a hardcoded 60.0.

**Default is 50, not "unthrottled"** - matching real Playdate hardware's own
default refresh rate (per explicit user instruction), so a game that never
calls `setRefreshRate` at all still runs at that same real-hardware cadence
by default, not Vircon32's faster native 60Hz. **A requested rate of 0 (or
negative) means unthrottled** - matches real Playdate's own "0 means run as
fast as possible" contract - both `shouldRunFrame()` and `getFPS()` treat
`rate <= 0` the same as `rate >= 60`.

**Verification finding worth remembering**: after rebuilding waternet
(which requests 15fps) with this change, a Puppeteer test using the same
6-second post-boot wait that worked fine before showed the title screen
with NO menu text at all - looked like a real bug at first. It wasn't:
`intro.c`'s splash screen is timed in TICKS (`FRAMEDELAY`), not wall-clock
seconds, and with the update loop now genuinely running at 15fps instead of
60fps, reaching the same tick count takes longer in real time - the same
"wait 6 seconds" was measured against the OLD (always-60fps) behavior and
was no longer generous enough. Increasing the wait (14s) showed the menu
rendering correctly with the selection arrow in the right place. **Any
future timing-sensitive verification of a game that calls setRefreshRate
with a rate below 60 should budget wait times accordingly** - a
previously-tuned wait time calibrated before this enforcement existed can
silently become too short, and the failure mode (blank-looking screen) can
look exactly like a real rendering bug rather than "just needed to wait
longer."

Full regression sweep re-run after this change too - every probe, both
demos, and waternet's own title screen + menu navigation + help-screen
cycle all still work correctly (visually re-verified via the WebEmulator,
not just recompiled).

### Real bug: looping FilePlayer/SamplePlayer music stopped after one cycle (session 7, follow-up)

User report: "music while playing stops after 1 loop" - a real, previously
undetected bug in `pd_impl_snd_fileplayer_play()`/`pd_impl_snd_sampleplayer_play()`
themselves (not the throttling change above, not application code).

**Root cause**: both functions called `play_sound(soundID)` - which finds a
free hardware channel AND immediately starts playback in one call - BEFORE
calling `select_sound(soundID); set_sound_loop(repeat <= 0);` to configure
looping. `audio.h`'s `play_sound()` never touches `SPU_SelectedSound` or the
loop-flag register at all, so the loop flag set AFTER it had no effect on
the playback that had already started - the channel had already latched a
one-shot (non-looping) play, and stopped for good once it reached the end.
Looks exactly like "loops once, then stops" because that's literally what
happens: it never loops at all, it just plays through once.

**Found and confirmed** with a dedicated probe
(`probes/p20_musicloop/p20.c`): a short (1-second) test tone, played with
`repeat=0` (loop forever, this shim's own documented convention), with a
visual plot of the SPU channel's raw sample position every real frame - a
sawtooth pattern (rises, drops back near zero, rises again) if looping
works, a single rise followed by a flat/stopped line if it doesn't. First
run showed exactly the broken shape (one rise, then flat). **Confirmed
against a real, shipped, working reference**:
`C:\github\sokoban_vircon32\src\CAudio.h`'s `CAudio_PlayMusic`/
`CAudio_PlaySound` both call `select_sound()` + `set_sound_loop()` BEFORE
their own channel-assign-and-play calls, every time - this shim had the
two swapped. Fixed by reordering both functions to match: loop flag set
first, THEN `play_sound()`. Re-ran the same probe after the fix - a clean,
repeating sawtooth (4+ full cycles observed in the same test window, all
"channel playing", no stopped segments) confirmed the fix.

**Worth remembering**: this bug existed since session 3 (sound was one of
the earliest real subsystems built) and was never caught by
`probes/p11_sound`'s own verification, because that probe only checked
"does `play()` start playback and does `isPlaying()`/`stop()` work" - it
never actually let a LOOPING sound run long enough to observe whether it
looped a second time. A green screen on a sound probe proves playback
starts and stops correctly; it does NOT prove looping works unless the
test specifically watches for a second cycle. Same lesson as the
`setDrawMode` finding above, different subsystem: passing initial
verification isn't the same as being fully correct, especially for any
behavior (looping, in this case) that only manifests after the first
"obvious" test window has already ended.

Continue the same incremental verify-as-you-go approach for any of the
above - one probe (or a demoN/ vertical slice) per chunk of work, using the
WebEmulator+Puppeteer workflow (screenshot_web.js for general checks,
canvas_clip_capture.js for anything pixel-exact, the native emulator with a
bare-filename ROM path for anything needing real memcard persistence) -
rather than batching validation to the end. The `-g program` debug-symbol
technique (VIRCON32_C_DIALECT.md §17.4) is worth reaching for immediately on
any "compiles fine, then the screen just doesn't do what's expected" result
(used this session for a hardware fault, a silent infinite loop, and would
have caught the leap-year bug faster than the hand-trace that eventually
found it) - and a one-day-off date bug is a good reminder that a green
screen only proves what the test actually checked, not everything nearby.

### Sixth real game ported and running: Playing With Blocks (session 10)

`games/playing-with-blocks/` — a port of the real, previously-unmodified
[playing-with-blocks](https://github.com/tylerhannan/playing-with-blocks)
source (a Game Boy DMG-edition-inspired Tetris clone, ~1,900 lines across
14 files). **Verified working end-to-end**: title screen (real ROM-baked
image) → Options screen (a real hex Seed field, Level/Music/SFX fields, an
8-point-size Public-Pixel custom font) → real Tetris gameplay (spawn,
DAS-repeat movement, rotation, soft/hard drop, line clear, HUD boxes,
background music) → GameOver screen with Replay/New Game buttons - see
`games/playing-with-blocks/README.md` for the full write-up.

**New dialect finding**: **no `enum` keyword at all, not even tagged**
(`typedef enum Piece { None = -1, O = 0, ... } Piece;` fails exactly like
an anonymous one) - confirmed by probe; every enum in this game became
plain `#define` int constants, matching this shim's own headers' existing
convention. Also newly confirmed by probe: array-typed function
PARAMETERS never decay to a pointer here (unlike real C) - `MatrixGrid`
(a 2D array typedef) had to become `MatrixGrid*` in every function
signature, with `matrix[r][c]` becoming `(*matrix)[r][c]` throughout,
while array-typed EXPRESSIONS (indexing, or a struct member passed as a
call argument) DO decay normally; and a whole-struct ASSIGNMENT of an
over-1-word struct works fine as long as it doesn't cross a function
boundary (only params/returns are capped at 1 word).

**Three real, user-reported, shim-level bugs found and fixed** (none this
game's fault - full root-cause writeups in the game's own README):

1. **`getButtonState()`'s `pushed`/`released` broke on a second call
   within the same frame** ("can't rotate or move block" - DAS-held
   movement worked, single-frame-edge rotation never fired).
   `pd_impl_getButtonState()` used to re-read hardware and advance
   `g_pd_prevButtons` on EVERY call, not once per frame - any caller
   (like this game, faithfully matching its own upstream source) calling
   it twice in one frame saw `pushed` come back empty on the second call.
   Fixed (`shim/pd_impl.h`, `pd_impl_all.h`, `pd_impl_sysmenu.h`) by
   splitting out a new `pd_impl_latchButtonsForFrame()`, called exactly
   once per real frame `pd_impl_runFrame_all()` allows the game to run;
   `pd_impl_getButtonState()` is now a pure, side-effect-free read of that
   latch, safely callable any number of times per frame - matches real
   Playdate hardware's own documented once-per-frame-cached contract.
   Regression-checked clean against every other game in this project.
2. **`sampleplayer->play()`'s `rate` parameter took a literal 0 as "zero
   speed" instead of real Playdate's documented "use default rate 1.0"**
   ("sounds for rotating, dropping blocks, making lines don't play but
   music does") - confirmed against the reference `Playdate_Api_SDL2`
   implementation's own `if (rate == 0.0f) rate = 1.0f;`. Fixed in
   `shim/pd_impl_sound.h`'s `pd_impl_snd_sampleplayer_play()`; purely
   additive since every other game already passes an explicit `1.0`.
3. **"Game Over" text AND every Options-screen form field label
   invisible** - the same black-on-black-via-a-registered-custom-font
   limitation already documented from the pdxlander port (a registered
   custom font always draws its own baked ink color, ignoring the
   requested draw mode/color) - requesting WHITE text over a black
   background (the GameOver screen's fill, and separately the Options
   screen's fill behind `form.c`'s field labels) silently rendered
   invisible black-on-black at both call sites, found back to back from
   two separate user reports. Fixed both the same way pdxlander's own
   `draw_label` already does: a small white background box (sized from
   real `textWidth`/`textHeight`) behind the text, drawn in black.

Also newly confirmed via a real, previously-unbaked asset: **Vircon32's
1024px max texture dimension is a real build-blocking constraint for a
tall glyph-table PNG**, not just a memory optimization - the 18pt Public-
Pixel font table's full height (1152px) made `packrom` refuse outright
("texture size is larger than allowed by Vircon32 GPU") until cropped down
to just the 6 rows (96 cells) actually needed for the 95 ASCII glyphs this
game draws.

### Seventh real game ported and running: Bunnymark (session 10, follow-up)

`games/bunnymark/` — a port of [Bunnymark](https://github.com/Timofffee/bunnymark-playdate)
(a classic bouncing-sprite FPS benchmark, ~200 lines total). **Verified
working end-to-end on the second real compile attempt** (one real fix
needed, see below) - boots straight to the benchmark screen, A adds 1
bunny/B adds 100, all correctly bouncing inside the bordered play area,
confirmed at 200 bunnies on screen still pinned at 60 FPS. By a wide
margin the smallest/simplest port in this project so far: no by-value
struct crossing a function boundary anywhere in the whole game, no
`enum`, no multi-scene architecture - `static`/`inline` drops, `const
char*`->`int*`, and manual `itoa`/`strcpy`/`strcat` replacing
`formatString`/variadic `logToConsole` covered essentially the whole
conversion.

**New dialect finding**: **a declared-but-never-defined, never-called
function is a compile error here**, not just a link-time non-issue like
real C. Upstream's `game.h` declares `void terminate(void);` but never
defines it anywhere (its one call site is commented out) - this dialect's
lack of a linker means every declared function must be fully defined
somewhere in the single TU regardless of whether anything actually calls
it ("function 'terminate' has been declared but not fully defined").
Fixed by dropping the unused prototype.

**Font, not part of upstream's own explicit source but matches what real
hardware shows**: upstream never calls `setFont()` anywhere, relying on
real Playdate's own documented default system font (Asheville-Sans-14-
Light, confirmed against both this repo's own real `.pdx` build output
and the reference `Playdate_Api_SDL2` project's bunnymark port's own
bundled font files) for its undecorated `drawText`/`drawFPS` calls. This
shim's own default (no font ever set) falls back to the Vircon32 BIOS
font instead - working, but visually nothing like the real device. Added
one `setFont()` call (not a logic change) selecting a real registered
Asheville-Sans-14-Light so this port's text actually looks like real
Playdate output.

### Eighth real game ported and running: Worm (session 10, follow-up) - and a real, general pattern-fill perf fix

`games/worm/` — a port of [Worm](https://github.com/joyrider3774/worm_playdate)
(a Flappy-Bird-style scrolling-tunnel game, ~800 lines). First game in
this batch needing more than pure syntax conversion to actually work.

**`drawTextColor()` rewritten, not just converted**: upstream builds
colored text via a `pushContext`'d mask-bitmap trick that relies on
`drawText` working while a context is pushed - this shim's pushContext
target has NEVER supported `drawText` (a documented, deliberate no-op).
Since every call site in this game only ever wants plain white text on a
black background, the fix was to recolor the game's own bundled font's
ink from black to white AT BAKE TIME (confirmed via direct pixel
inspection that the source PNG is pure opaque-black-ink-on-transparent,
same shape as every other font already used in this project) - a
registered custom font always draws its own baked ink color regardless of
draw mode (the same fact behind the pdxlander/playing-with-blocks
black-on-black bugs), so baking it white made plain `drawText()` just
work, no runtime masking needed.

**Real, general shim performance bug found and fixed**: gameplay took
multiple real SECONDS per frame in the WebEmulator - `pd_impl_ctx_fillRect`'s
O(1) solid-color fast path (added during the pdxlander port) explicitly
excludes pattern colors, which fall through to a per-ROW draw-call loop.
This game's scrolling tunnel draws ~90 tall pattern-filled rects every
single frame continuously - a real O(height) GPU-call storm. Fixed by
noting `pd_impl_ctx_patternRowMajorityBit`'s result only depends on `y & 7`
(repeats every 8 rows) - `pd_impl_ctx_fillRect` now precomputes all 8
outcomes once and coalesces consecutive same-voting rows into one GPU call.
For this game's own patterns (every row votes the same way) a tall rect
now costs exactly one call; for a genuinely alternating pattern (verified
against pdxlander's own checkerboard control panel, recompiled and
re-screenshotted clean) it can only match the old per-row cost, never
exceed it.

**Known, documented (not fixed) visual limitation**: the GPU pattern path
is a majority-vote approximation, not real dithering - `kColorGrey2` (2/8
bits set, this game's tunnel-wall pattern) majority-votes to solid BLACK
every row, on this game's black background, making the tunnel walls very
hard to see (collision geometry is still correct, just visually faint).
A real fix needs true per-row dithering fidelity on the GPU path - out of
scope for this port, flagged for a possible future pass.

### Ninth real game ported and running: Rubido (session 10, follow-up) - and a real, general bitmap-crop shim fix

`games/rubido/` — a port of [Rubido](https://github.com/joyrider3774/rubido_playdate)
(a Peg Solitaire game, ~1,400 lines), the first game from joyrider3774's
whole catalog after `games/worm`. Verified end-to-end: title, difficulty
select, and real interactive gameplay (select/jump/remove peg mechanics).

**New dialect findings**: the standard ANSI-C `typedef struct X X;` opaque-
forward-declare idiom fails outright here (`struct X` on a typedef's
right-hand side is a USE site, illegal under "struct is definition-only");
fix is a bare `struct X;` with no typedef, and repeating that same bare
forward declare across many separately-guarded headers (this whole
codebase's own structure) is a confirmed-harmless no-op. POINTER multi-
declarators (`Type* a, *b;`) fail ("expected identifier") while plain
multi-declarators (`Type a, b;`) work fine - a real, useful distinction
since this codebase uses the latter heavily and the former occasionally.

**Real, general shim bug found and fixed**: the peg board rendered as a
hollow outline with no visible pegs. Upstream crops one animation frame
out of a sprite-sheet strip via a `pushContext`+`setClipRect`+
`setDrawOffset` trick (`DrawBitmapSrcRec`, shared verbatim across this
whole author's game catalog) - but this shim's `drawBitmap`, for a ROM-
texture bitmap, only uses the clip rect as a bounding-box accept/reject
test before issuing ONE UNCLIPPED GPU blit of the bitmap's full extent -
so every peg drew its entire 7-frame strip, overlapping every other peg's
own full-strip draw. Fixed the same way `games/kaesugaesu` already solved
the identical class of problem: registered the sprite strip as a real
`LCDBitmapTable` (per-frame regions defined at build time) instead of a
plain bitmap + runtime crop, and switched `CPeg_Draw` to
`getTableBitmap`+`drawBitmap`. Flagged as likely to recur in
`znax`/`sokoban`/`blockdude`/`blips` (same author, same helper file
verbatim) - not yet confirmed which of those actually use the crop helper
for animation frames.

### Real bug: unbounded per-frame heap leak in getTableBitmap(), crashed idle gameplay after ~2-3 minutes (session 7, follow-up)

User report (real device + WebEmulator): a crash while idling in waternet's
gameplay screen with no buttons pressed, music playing - first captured as
a BIOS-internal "INVALID MEMORY READ" (IP in the 0x10000000+ BIOS ROM
range, unmappable via this project's own `-g program` cartridge debug
symbols), which briefly led the investigation toward the SPU/audio path
(a real, separate bug WAS found and fixed there - see "music while playing
stops after 1 loop" above - but turned out to be a red herring for THIS
crash specifically, see below).

**Root-caused for real** via a dedicated Puppeteer harness
(`scripts/idle_gameplay_freeze_watch.js`) that drives the REAL
`games/waternet/bin/waternet.v32` (not an isolated probe) through the
actual title -> game-mode -> difficulty -> level-select -> PLAY navigation
(5x button-A presses, empirically verified via per-press screenshots - the
theoretical 3-press path undercounts two actual menu layers), then leaves
it completely idle and hashes a screenshot every 20s. Waternet's cursor
animates every frame regardless of input (`cursor.c`'s `updateCursorFrame`,
gated by a frame counter only), so a healthy run's hashes alternate; a
hash that stops changing for many consecutive checks (calibrated to ~2
minutes, well past the game's own ~10s+ blink half-period, to avoid
mistaking a slow blink for a freeze) means the game silently died. First
real run of this harness reproduced a crash at ~t=160s - and this time the
WebEmulator's OWN crash screen was visible in the screenshot (rather than
just a frozen frame), with a MUCH more useful report than the original
BIOS one: **"ERROR: INVALID MEMORY WRITE", Instruction Pointer =
0x20002F91** - squarely inside the 0x20000000+ CARTRIDGE range this time,
not BIOS, so `-g program`/`-g v32` debug symbols (VIRCON32_C_DIALECT.md
§17.4) map it directly. Address 0x20002F91 landed exactly on a debug-info
boundary pointing at `shim/pd_impl_bitmap.h:776`, inside
`pd_impl_gfx_getTableBitmap()`. A later screenshot (prompted by the user,
who had turned on the emulator's extra disassembly-context debug display)
showed the actual faulting instruction pair directly:
```
0x20002F8E  MOV  R1, [R14+0xFFFFFFFF]   ; R1 := *(BP-1), the local "bmp" var
0x20002F90  MOV  [R1], R0               ; *bmp = R0  <- faults: bmp == -1
```
confirming byte-for-byte, at the instruction level, that `bmp` (a fresh
`malloc(sizeof(LCDBitmap))` result) held this dialect's malloc-failure
sentinel (-1, encoded as 0xFFFFFFFF - matching the crash's own reported
"Immediate Value") and got written through unchecked.

**The actual bug**: for a STATIC (ROM-texture-baked) `LCDBitmapTable`,
`getTableBitmap()` allocated a **brand new heap-backed `LCDBitmap` wrapper
on every single call** and handed it to the caller, with no caller-side
free expected anywhere in this shim's own documented contract. Checked
against `Playdate_Api_SDL2`'s own reference implementation
(`pd_api_gfx.cpp`'s `pd_api_gfx_getTableBitmap`): the real API just returns
`table->bitmaps[idx]` - a pointer the TABLE owns, never a per-call
allocation. `games/waternet/src/cursor.c`'s `drawCursors()` calls
`getTableBitmap()` for every visible cursor tile (up to 32) on EVERY
single frame, unconditionally, regardless of button input - entirely
correct usage against the real API's actual contract, but against this
shim's old per-call-malloc behavior it leaked dozens of `LCDBitmap`s a
second, exhausting the heap after a couple of minutes of nothing but
ordinary idle gameplay. This fully explains why "just leaving it playing
on the gameplay screen" alone was sufficient to crash it (matching the user's
final, corrected recollection) - no button mashing, no music-track
switching required; `drawCursors()` runs every frame no matter what.

(The earlier, separately-real "rapid music-track-switching hangs the CPU
inside BIOS" finding, from a dedicated stress probe (`probes/p22_musicswitch`,
switching between two looping FilePlayer tracks every 0.17-0.75s, ~100-180x
faster than any plausible human menu-bouncing cadence) remains a real,
reproducible platform fragility worth remembering, but is a SEPARATE
mechanism from this bug - that probe uses no bitmap tables at all, so it
can't be explained by this leak. It's flagged here as still-open/unresolved,
not investigated further this session once the actual reported crash was
conclusively root-caused elsewhere.)

**Fix** (`shim/pd_impl_bitmap.h`): `LCDBitmapTable` gained a `cache` field
- separate from the existing `frames` field (which stays exactly as before,
still the sole "is this a dynamic table" signal used elsewhere) - a
lazily-allocated, `count`-sized array of wrapper `LCDBitmap*`, one entry
filled in (once) per distinct `idx` ever requested and reused forever
after. At most `count` wrapper bitmaps ever exist for a static table's
whole lifetime now, matching the real API's borrowed/table-owned contract
exactly, with no per-call allocation and no caller-side free needed.
`loadIntoBitmapTable` (repointing an existing table at a different asset)
also frees and resets any previously-cached wrappers, since they'd
otherwise describe the wrong (stale) textureID/regionID after a reload;
`freeBitmapTable` frees the cache array alongside `frames`. Verified no
existing caller ever calls `freeBitmap()` on a `getTableBitmap()` result
(grepped waternet's whole source and every probe) - the fix's new
"caller never owns this pointer" contract doesn't introduce a
use-after-free anywhere already in the tree.

**Verification**: `probes/p10_bitmap` and `probes/p18_fonts_bitmaps`
(the two heaviest existing `getTableBitmap`/bitmap-table users)
re-screenshotted via `canvas_clip_capture.js` after the fix - both
byte-identical to their previously-verified reference screenshots, so the
fix is additive-safe, not just "didn't fail to compile." Full compile
sweep of every probe/example that touches bitmap tables (`p12`, `p14`,
`p15`, `p17`, `p19`, both `demoN`) also stayed clean. Most importantly: the
SAME idle-gameplay reproduction harness re-run against the fixed
`waternet.v32` ran clean well past the ~160s point that reliably killed
the old build.

**Worth remembering**: the very first crash report captured for this bug
had its Instruction Pointer inside BIOS ROM (0x10000000+), which this
project's own `-g program`/`-g v32` debug symbols cannot map (they only
cover the cartridge's own 0x20000000+ range) - that crash is still
unexplained. The SAME underlying bug, reproduced again shortly after,
happened to fault with an IP inside the cartridge range instead and was
immediately mappable to an exact source line. Don't assume a
BIOS-internal IP means "unfixable/not our bug" - it may just mean the
SAME root cause corrupted memory badly enough to crash somewhere
unmappable that particular time; a second reproduction attempt can
land the fault somewhere far more diagnosable purely by chance. Also
worth remembering: a heap-exhaustion bug like this can take several
minutes of completely ordinary, correct game behavior to manifest - well
past the kind of test window (dozens of seconds) that earlier sessions'
"verified visually" checks typically used, meaning a subsystem that looked
completely correct under normal spot-checking can still be hiding an
unbounded leak that only a long soak test (or an explicit audit of every
allocation's matching free) will catch.

### Real bug: music silently failed to resume after a title-screen round trip (session 8)

User report (waternet): "when confirm exit gameplay dialog is shown during
gameplay and we choose to continue playing the music does not resume" -
confirmed by the user as real-hardware-correct (upstream game logic is
right; this was a port-specific bug), narrowed down through several of the
user's own follow-ups to a specific sequence: play -> quickly back to
title -> play again -> pause -> resume, at which point music stayed
silent. The user's own diagnosis while watching debug output ("S seems to
become 16 somehow and then it all stops") and their own fix hypothesis
("loadintoplayer should reuse the same channel not assign new one if
called again") both turned out to be exactly right.

**Root cause**: `pd_impl_snd_fileplayer_play()`/`_sampleplayer_play()`
called `play_sound(soundID)` - `audio.h`'s auto-scan-for-a-free-channel
function - on every single `play()` call, including every `stop()`+`play()`
cycle from `playMusicFile()`'s own "if already playing, stop first" guard
and from six OTHER FilePlayers (the game's sound-effect players) all
competing for the same 16-channel SPU pool during rapid menu navigation.
Empirically confirmed (via a throwaway instrumented copy of the game,
`games/waternet_debug/`, printing `loadIntoPlayer`/`play()` return values
and a live per-channel state histogram every frame) that after enough
stop/play churn across those competing players, `play_sound()` could
return a channel number and `play()` would report success (both calls
"succeeded"), yet the channel never actually entered `channel_playing` -
a scan/assign reliability issue under contention, not a logic error
visible from the FilePlayer's own state. An isolated probe replaying only
the music player's own 7-step sequence in an otherwise-idle SPU
(`probes/p23_musicresume/`) did NOT reproduce it - the other players'
concurrent channel contention is part of the real trigger condition, not
just wall-clock timing or a rapid-succession race.

**Fix** (`shim/pd_impl_sound.h`): both `SamplePlayer` and `FilePlayer`
gained a `lastChannelID` field (persists across `stop()`, unlike
`channelID` which resets to `-1`) set on every successful `play()`. A
subsequent `play()` first checks `get_channel_state(lastChannelID) ==
channel_stopped` - if that specific channel is confirmed genuinely free,
it's reused directly via `play_sound_in_channel()` (a direct assign+play,
no scan), only falling back to the original `play_sound()` scan if that
channel isn't available. This matches the pattern in
`C:\github\sokoban_vircon32\src\CAudio.h`, a real shipped Vircon32 game,
which never relies on repeated `play_sound()` scans for a player it's
already owned a channel for.

**Verification**: re-ran the exact reproduction sequence (Puppeteer-scripted:
gameplay -> pause/quit to title -> back into gameplay -> pause -> resume,
`scripts/waternet_pauseresume_debug.js`) against both `games/waternet_debug`
(debug overlay confirmed `P:1 S:15` - one channel genuinely playing -
holding stable across three consecutive checks after resume, not just a
one-frame flicker) and the real `games/waternet/bin/waternet.v32` rebuilt
with the fix (visually clean through the whole round trip). Regression-
checked the fix doesn't reintroduce or worsen the earlier, unrelated
rapid-switching hang (`probes/p22_musicswitch` - a confirmed compiler/
codegen trap, not a sound bug, see the large-switch-statement finding
above) - re-ran its 40s stress screenshot, byte-for-byte matching the
pre-fix baseline. `probes/p23_musicresume`'s isolated 7-step sequence
still passes too.

**Worth remembering**: this bug passed every earlier sound-subsystem
verification (`probes/p11_sound`, `p20_musicloop`, `p21_realmusic`) because
none of them created channel CONTENTION - a single player looping or
switching tracks in an otherwise-idle 16-channel pool never stresses
`play_sound()`'s scan-and-assign path the way several competing players
under rapid stop/play churn does. Same lesson as the looping-music bug
earlier this project: a green screen only proves what the test actually
exercised, not everything nearby - here, specifically, "channel
contention across multiple concurrent players" was the missing ingredient
no prior probe had.

### Third real game ported and running: Bifusion / Stellarator (session 8)

`games/stellarator/` — a port of the real, previously-unmodified
[Playdate-Stellarator](https://github.com/HegodiGames/Playdate-Stellarator)
source ("Bifusion" - Puzzle Bobble meets 2048, ~1,800 lines across 7 files).
**Verified working end-to-end on the first real build** - splash screen,
main menu, Easy-mode gameplay (spawning/physics/wall bounces, crank-simulated
aiming via L/R, grab-and-shoot), pause dialog, and the scoreboard (real
`pd->file` read/write) all correct via the WebEmulator+Puppeteer workflow -
see `games/stellarator/README.md` for the full write-up and screenshots.

The dialect-conversion surface was entirely familiar (no typedef'd anonymous
structs/enums, `Type[N] name;` array order, no unsigned/`f`-suffixes, `const
char*` -> `int*`, no `snprintf`) plus two PDRect-style by-value-struct fixes
(`Vec2f`/`SAnimatedSprite` returned by value upstream, both 2+ words - out-
pointer idiom applied) and one syntax finding **new to this project**: **no
comma operator in a `for` loop's increment clause** - `for (...; i++,
ind++)` fails with `expected ')'`. Fixed per-loop: where the second variable
was only ever *read* from the index, computed it inline instead
(`int ind = base + i;`); where a pointer walked alongside the index
(`SBall* ball`, three loops), switched to indexing `&arr[i]` fresh each
iteration - which also matters for a sharper reason than style: those loops
all have a `continue;` guard, and a real for-loop's increment clause still
runs on `continue` (only `break` skips it) - a naive fix that just appends
the increment to the end of the loop body would silently break on the first
`continue`, since `continue` jumps clean past it.

**The one genuinely new architectural finding**: this game synthesizes all 11
of its sound effects **procedurally at runtime**, on every launch - and
Vircon32's SPU has no possible way to support that at all (no opcode to
create/upload a sound at runtime, only build-time-baked `<sound>` XML
entries - the audio equivalent of the already-documented "no opcode to
create/upload a texture at runtime" bitmap limitation). Since the synthesis
is fully deterministic given fixed note-data tables, `tools/gen_sounds.py`
(new) replicates the exact synthesis algorithm (same waveform formulas,
same attack/fade envelope math, same continuously-advancing time base across
a multi-note sequence) to bake the 11 sounds to WAV at **build** time
instead - a real, faithful port of a runtime capability into this
platform's asset-baking model, not a compromise, for the 7 fully
deterministic sounds; the 4 noise-shaped ones are one fixed baked instance
rather than genuinely fresh-random every run (a reasonable approximation,
since real hardware reseeds and never repeats noise either).

### Fourth real game ported and running: KaesuGaesu (session 8, follow-up)

`games/kaesugaesu/` — a port of the real, previously-unmodified
[Playdate_KaesuGaesu](https://github.com/so-raseene/Playdate_KaesuGaesu)
source (かえすがえす, a Japanese "flip panels to reveal the hidden picture"
puzzle game, ~1,600 lines across 5 files). **Verified working end-to-end on
the first real build** - animated title screen, level-select menu (real
Kanji text via registered sprite tables), in-game panel grid (background
photo correctly cropped per-panel with borders, cursor movement, a panel
visibly flipping) - see `games/kaesugaesu/README.md` for the full write-up.
The first port in this project needing **zero new build-time asset
preprocessing tools** at all.

**New dialect findings** (beyond the by-now-familiar no-typedef'd-anonymous-
structs/no-comma-in-for-increment/no-`f`-suffix/`Type[N] name` list):
**no ternary operator at all** on this platform (this game used it
heavily, including nested and inside call arguments - all rewritten to
if/else, some via a temporary variable computed just before the call that
needed it) - a real, previously-undocumented gap in this dialect's known
rejected-syntax list, not just a style preference; and **no unnamed
function parameters in a prototype** (`void f(Panel*, int, int);`-style
declarations, valid standard C and used throughout this game's headers,
all needed every parameter named instead - confirmed with both single- and
multi-parameter cases before landing on "always name every prototype
parameter" as the safe rule going forward).

**The interesting architectural finding**: this game's `cut_bitmap()` (and
an inline equivalent in `init_panel`) slices several source PNGs into
sub-images at startup via `pushContext`+`drawBitmap`+`popContext` - the
same "draw a ROM-texture source while a context is pushed" pattern this
shim cannot do for real (a GPU texture's pixels can't be read back on this
hardware, `pd_impl_context.h`'s documented no-op). Every earlier port
solved this class of problem by baking a NEW pre-cropped image at build
time (e.g. Stellarator's font-atlas registration) - this port didn't need
to. **Vircon32's region system already lets many independently-addressable
regions be defined on the SAME texture** (`select_texture` +
`define_region_*`), so `src/vircon_assets.c` just registers EXTRA
`registerBitmap`/`registerBitmapTable` entries pointing at sub-rectangles
of the stock, already-loaded PNGs - no new Python/asset tooling needed at
all, just smarter region definitions against unmodified source images. The
one-time 1px border upstream baked into each cropped picture bitmap moved
to a live per-frame overlay (`Panel.c`'s `draw_panel`, plain un-pushed
`drawRect` calls) instead, since the border's position never changed
frame-to-frame anyway.

Also removed entirely: `draw_game()`'s offscreen-buffer "composite once,
blit every frame" caching (upstream's CPU-bound-hardware optimization that
doesn't apply on a GPU that draws through calls, not CPU pixel-pushing) -
`bmp_game` itself was `copyBitmap(bmp_back)`, which for a ROM-texture
source only shallow-copies the texture reference, not a real writable
buffer, so pushing it as a context target would have been broken even
before the drawBitmap-while-pushed limitation above. Every draw layer now
goes straight to the screen every frame instead.

And one instance of the already-known `getTableBitmap`/`loadBitmapTable`
leak-per-call trap (CLAUDE.md session 7) avoided proactively rather than
found-and-fixed this time: since `loadBitmapTable()` allocates a fresh
table (with its own fresh cache) on every call, and this game's panel
pictures need a different table looked up on every level restart (`start_
game()`, not just once at init), all 50 possible panel-picture tables (2
grid layouts x 25 backgrounds) are preloaded once at `init_game` and just
indexed thereafter, rather than calling `loadBitmapTable` fresh per restart
and needing to get a matching `freeBitmapTable` exactly right.

**Follow-up (same session): reinstated `flag_draw`-gated redraw skipping**,
in response to "can KaesuGaesu be optimized" - the port's first pass had
reasoned "this platform draws through the GPU on every call, not by CPU-
pushing pixels, so upstream's whole reason for its offscreen-buffer redraw
cache doesn't apply here" and dropped `flag_draw` entirely, redrawing
background+panels+lines unconditionally every frame. True per-call, but
wrong in aggregate: a 4x4 board issues 150+ GPU draw calls a frame even
while the player is just sitting there thinking (most frames in a puzzle
game like this ARE idle). Fixed without reintroducing any buffer at all -
this platform's GPU framebuffer isn't implicitly cleared between frames
(confirmed: nothing in this game calls `clear()`, matching upstream), so
simply not re-issuing a draw call on an unchanged frame leaves the
previous frame's already-rendered pixels in place for free. `flag_draw` is
back gating exactly the block upstream's `bmp_game` cache gated, same
trigger conditions (fresh level / answer-overlay toggle / cursor mid-move /
a panel mid-flip) - just skipping straight to "do nothing" instead of
"blit a cached copy". One deliberate deviation: `flag_draw` starts `true`
here (upstream left it implicitly false, relying on `bmp_game` having been
pre-populated with a copy of `bmp_back` at init time regardless of
`flag_draw` - a "buffer already has something in it" trick this port has
no equivalent of without a buffer, so an explicit forced first draw stands
in for it instead). Verified via the same WebEmulator+Puppeteer workflow -
title screen still shows its background, and idle periods after both a
fresh level start and a completed panel flip hold the exact correct final
frame (pixel-identical, no stale/missing redraws).

**Follow-up (same session): two real user-reported bugs found after the
optimization, both fixed** - "titlescreen title images remain on the
screen" (a visible trail as the logo animated) and "at gameplay start...
I still need to move the cursor once to see the board". See
`games/kaesugaesu/README.md`'s own "Real bugs found and fixed after an
optimization pass" section for the full writeup; short version:

1. **Title (and CLEAR-screen) ghosting**: the optimization pass's
   `flag_draw` gating only covered PHASE_GAME's own triggers (level start/
   answer toggle/cursor move/panel flip) - it never accounted for
   PHASE_TITLE's logo animation or PHASE_CLEAR's falling letters, both of
   which redraw at a NEW position every frame without their background
   being redrawn to erase the old one first. Fixed by only gating on
   `flag_draw` while `phase == PHASE_GAME`; every other phase (a handful of
   draws, not PHASE_GAME's hundred-plus) just always redraws - the whole
   POINT of the optimization only ever applied to PHASE_GAME's board.

2. **Board not visible at gameplay start until the first move**: root-
   caused by bisection with a throwaway on-screen debug build (a bar of
   squares tracking real redraw-call counts and `common_counter`, proving
   the redraw loop itself WAS firing every frame - ruling out "stuck,
   not redrawing" and narrowing to "redrawing, but rendering something
   wrong"; then disabling `draw_panels`/`draw_answer`/`draw_lines`
   entirely to prove the wrong content came from `bmp_back` alone; then
   disabling `draw_fade` specifically, which made the correct board
   render immediately). **Root cause: `draw_fade()`'s fade-in checkerboard
   reveal never visually converges** - meant to progressively reveal the
   board over ~7 frames via growing white squares, but in practice gets
   stuck at an early, mostly-covered state indefinitely, which LOOKS
   exactly like a dense grid laid over the whole screen (misleading the
   investigation toward "panels/background broken" before the debug build
   ruled that out directly). Not fully root-caused at the mechanism level -
   `fade_cnt` itself keeps demonstrably advancing the whole time (a
   SEPARATE `fade_cnt >= 8` timing gate elsewhere in the game, for level-
   select's own transition-out, was never affected and kept working
   throughout) - specifically the DRAWING doesn't converge, not the state
   machine driving it. Given the effect is purely cosmetic, `draw_fade()`'s
   body was disabled outright (per the user's own explicit call once the
   root cause was pinned down) rather than continuing to chase the exact
   mechanism - `fade_cnt`/`fade_in`/`fade_out`/`update_fade` are all
   untouched and still genuinely run.

**Worth remembering**: "board not visible until first move" and "the flip
animation doesn't show" (a third symptom initially reported) turned out to
be the SAME bug, not two - a full-screen stuck overlay hides whatever's
rendering underneath regardless of whether that content is itself correct,
so two seemingly-distinct visual complaints can share one root cause when
one of them is "something is covering the screen." Also worth remembering
as a debugging technique: `logToConsole` output does NOT reach the
WebEmulator's browser console (confirmed - a Puppeteer `page.on('console')`
listener caught zero of this game's debug log lines despite them
definitely executing) - when ground truth is needed and console logging
seems like the fast path, it isn't on this platform; a small on-screen
`fillRect` counter bar (squares = count, capped and laid out in rows) is
slower to write but was the technique that actually worked here, and is
worth reaching for first next time rather than after a wasted attempt at
console logging.

### Real shim bug: `drawRect`'s vertical edges cost O(height) GPU calls instead of O(1) (session 8, follow-up)

Third round of the same KaesuGaesu investigation - the user kept reporting
the panel-flip animation missing "on certain backgrounds" even after the
two fixes above. Two rounds of scripted cross-background testing (cycle
through all 25 backgrounds, force a guaranteed-valid move, diff mid-flip
vs. settled screenshots) could NOT reproduce it as a rendering-correctness
bug - every background flipped correctly. The user redirected hard, twice,
toward looking at actual drawing cost/CPU usage instead of more
screenshots - and was right: **`pd_impl_ctx_drawRect`
(`shim/pd_impl_context.h`) had a real O(height) performance bug**, found by
code review, not empirical testing. Its two horizontal edges were one GPU
call each (correct), but its two VERTICAL edges were drawn via one
`pd_impl_ctx_hspan` (a "draw one row" primitive) call PER ROW OF HEIGHT -
for a 55-56px-tall rectangle, ~226 GPU draws for ONE `drawRect` call.
KaesuGaesu's panel border is exactly two same-size `drawRect` calls per
revealed panel (`Panel.c`'s `draw_panel`) - on a busy 4x4 board with many
panels revealed at once, that's 1000+ extra draw calls a frame from border
decoration alone, on top of everything else already being drawn. This
tracks exactly with "some backgrounds and not others": the cost scales
with how many panels a given random level happens to reveal at once, not a
fixed number, so a real per-frame stutter would appear inconsistently
across playthroughs in exactly the pattern reported.

**Fixed by adding a real missing primitive**, not a workaround:
`pd_impl_ctx_vspan(x, y1, y2, color)` mirrors `pd_impl_ctx_hspan` exactly
(same clip-rect clamping, same stencil sub-run breaking, same GPU-vs-
pushContext-target dual dispatch) but for a single COLUMN instead of a
single row - the underlying `draw_filled_rectangle` GPU primitive already
scales in both axes in one call, hspan's "one row" shape was just never
the right tool for a tall thin rectangle. `drawRect` now issues exactly 4
GPU calls total (2 hspan + 2 vspan) regardless of the rectangle's size,
down from `2 + 2*height`. This is a shim-level fix, so it benefits every
game that draws a `drawRect` outline taller/wider than a few pixels, not
just this one - `fillRect`'s own per-row cost is NOT a bug (a real 2D fill
genuinely needs to touch every row) and was left untouched.

**Verified both ways**: correctness - `probes/p19_clip_stencil` (the one
probe specifically built to exercise clip-rect- and stencil-bounded rect
drawing, the highest-risk case for this change) re-screenshotted
byte-identical to its pre-fix reference; KaesuGaesu's own panel borders are
pixel-identical before/after in a direct screenshot comparison. Compile-
cleanliness - every other game/probe calling `drawRect` (bullethell,
stellarator, demo2, p15_context, p18_fonts_bitmaps) rebuilds clean.

**Worth remembering**: this is the second time in this project a real
performance bug hid behind what looked like a correctness/rendering
report ("the animation doesn't play" read as "something isn't drawing
right," when the actual mechanism was "too much real per-frame work,
degrading the visible frame rate enough to make a fast animation look like
it skips or doesn't play"). When a report resists reproduction as a
rendering bug after reasonably thorough testing, checking the DRAW-CALL
COST of the code path involved (not just its visual output) is worth doing
earlier, not after - a code-level audit for unbounded/O(N) loops in a hot
draw path found this in minutes once actually looked for, where empirical
screenshot-diffing across dozens of trials had failed to isolate anything.

### Real bug #4, same investigation: an upstream animation-timing typo, found once the perf bug stopped masking it (session 8, follow-up)

With the drawRect O(height) fix in, per-frame slowdown could no longer
explain the user still seeing broken flips "on certain backgrounds" - the
user asked specifically to check the GAME code's own animation logic next
rather than test more. Pure code review of `games/kaesugaesu/src/Game/
Panel.c`'s `draw_panel` found it directly: its 4-case switch drives each
of the 4 panel-side states' squish scale from a `cnt` countdown (12->0).
Case 0 (horizontal reveal) and case 2 (horizontal hide) both use
`cnt*M_PI/24`; case 1 (vertical reveal) also uses `cnt*M_PI/24` - but
**case 3 (vertical hide) used `cnt*M_PI/48`**, the only mismatched one of
the four. At `cnt=12` (the animation's very first frame): `sin(12*PI/24) =
1.0` (case 2's correct "starts at full scale") vs. `sin(12*PI/48) =
0.707` (case 3's actual value) - a vertical-hide transition visibly
SNAPPED to 70% scale on its first frame instead of starting smoothly at
100%. **This exists in the original, unmodified upstream source** -
transcribed faithfully during the initial port, not introduced by
porting - but fixed here anyway (changed `/48` to `/24`, matching the
other three cases), following this project's own established convention
of fixing a clear, provable bug found while porting rather than
preserving it just because it's upstream's (same category as the earlier
`memset` argument-order fix in the same port).

Whether a flip looked broken depended on which move DIRECTION triggered
it (vertical hides only - horizontal hides and both reveal directions
were already correct), which depends on the specific random level
generated that playthrough - explaining "looks fine on some backgrounds,
broken on others" as a correlation with the move history a given random
level happens to need, not a direct per-background cause.

**Worth remembering, tying this whole three-round investigation
together**: a single user report ("the animation doesn't work on certain
backgrounds") turned out to have TWO independent real causes stacked on
top of each other - a shim-level O(height) performance bug (making
EVERYTHING look janky/inconsistent) AND a game-level animation-timing
typo (making ONE specific transition genuinely, deterministically wrong).
Fixing the first one was necessary before the second one's effect could
even be evaluated cleanly - while the perf bug was active, any attempt to
diagnose the animation-correctness issue empirically (screenshot diffing)
was contaminated by frame drops that could just as easily explain a
"missing" transition on their own. Fix the performance problem first when
both a perf report and a correctness report point at the same code path -
diagnosing correctness against a stuttering baseline is unreliable.

### Fifth real game ported and running: pdxlander (session 9)

`games/pdxlander/` — a port of [pdxlander](https://github.com/cofinalsubnets/pdxlander),
gwem's Playdate port of **XLander** (1992) - a three-dimensional, view-
oriented lunar-lander sim, single-file source, no image/sound assets at
all, purely a hand-rolled perspective-projection wireframe renderer (line
database + world-to-view transform + near-plane clip + perspective divide
+ screen-space clip) plus one registered font (Roobert-10-Bold, same asset
and tooling as `games/bullethell`'s). **Verified working end-to-end**:
title screen, unpause, gravity/thrust physics, wireframe terrain
rendering, landing-pad radar, and a full crash/scoring cycle - see
`games/pdxlander/README.md` for the complete write-up (dialect notes,
every bug found and fixed, the performance investigation).

**A genuinely new dialect discovery, not project-specific**: `struct` is a
DEFINITION-only keyword in this dialect. Writing `struct Name` at a USE
site (a local variable, a pointer member, even a struct's OWN self-
referential member inside its own body) is a hard parse error ("expected a
type"/"expected '{'") - confirmed via multiple minimal isolated repros.
The dialect auto-registers a struct's tag as a directly-usable bare type
name the moment it's defined (`Node* next;`, `Node n;`, no `struct`
prefix, no typedef needed) - unlike standard C, which requires one or the
other. Every earlier port in this project happened to only ever use
pd_api's OWN pre-defined struct types (which already follow this
convention, e.g. `pd_api_core.h`'s `LCDRect_make(..., LCDRect* out)` - the
actual clue that cracked this) or plain global instances declared once, so
this never surfaced until a port that DEFINES and immediately reuses its
own struct types pervasively (K&R-era idiomatic C, this game's whole
style) hit it. Cost significant investigation time because the initial
symptoms (a struct's own self-referential pointer member, and a nested
by-value struct member) looked like two unrelated, more exotic bugs before
the real, simple, singular rule was found.

**Real bug found and fixed - CPU HALTED from uninitialized globals**:
after unpausing, gameplay froze solid and the native emulator eventually
reported `(CPU HALTED)` - a genuine hardware trap. Root-caused by
bisection (WebEmulator+Puppeteer iteration - much faster than driving the
native emulator's own UI programmatically for this kind of repeated
rebuild-and-check loop) down to `DBPlot`'s own linked-list walk, not the
projection math it calls (confirmed by making the whole projection
pipeline a no-op and the hang persisting). Root cause: `world`/`craft`/
`thrust`/`shadow` (four global "line database" structs) never had
`.lines`/`.linecount`/`.segcount` explicitly zeroed before first use,
relying entirely on real C's guaranteed zero-initialization of globals -
an assumption this dialect doesn't necessarily honor (unconfirmed either
way generally, but the evidence here says no). The very first inserted
linked-list entry's `next` pointer ended up pointing at garbage instead of
`NULL`, so walking the list later ran off into unrelated memory forever.
Fixed with explicit `lines=NULL; linecount=0; segcount=0;` before each
database's first build. A related, smaller instance of the same class
(`lander.pitch/roll/yaw`, never assigned anywhere in this game by
deliberate design - the camera only translates - but used as direct
`SIN[]`/`COS[]` array indices) was fixed proactively in the same pass.
**Worth remembering generally**: this project has now hit uninitialized-
global-reliant C source twice (this, and implicitly other ports' `static`
removals) - a port that depends on C's implicit zero-init guarantee for
globals should not be assumed to get it for free on this platform;
explicit zeroing is cheap insurance worth adding proactively, not just
reactively after a crash.

**Real shim feature added: LCDPattern support** (`shim/pd_impl_context.h`)
- this game's checkerboard control-panel backdrop uses real Playdate's
"cast an `LCDPattern` to `LCDColor`" idiom, a total gap in this shim
before now (CLAUDE.md's own earlier notes said "no LCDPattern support
anywhere in this shim"). Real per-pixel pattern application for the
pushContext software-target path; a bounded, honest per-ROW majority-vote
approximation for the live GPU screen path (real per-pixel replay would
cost one GPU draw call per pixel for a genuinely dithered pattern - the
same O(width) blowup class already found and fixed once for real, see
this file's own drawRect entry). Two dialect quirks found building this:
an implicit array-decay-then-cast-to-int (`(LCDColor) somePattern`)
doesn't compile in one step here (needs an explicit `&pattern[0]`), and
`0b`-prefixed binary literals aren't supported at all (`"bad floating
point literal"` - use hex). **Real bug found and fixed** while building
the probe for this (`probes/p24_pattern`, kept as a permanent regression
check): the GPU-path row approximation's tie-breaking rule originally
always favored white, which made a classic alternating-byte checkerboard
(exactly 50/50 on every row) collapse to solid white - invisible against
a white background, not just imprecise. Fixed by breaking ties on the
screen row's own parity instead, producing a genuine alternating stripe
dither.

**Performance investigation** (user-flagged: emulator sitting at its full
per-frame CPU budget even after the crash fix, checked via the
WebEmulator's F6 CPU/GPU overlay and the native emulator's own "On-time
60/60 (100%)" readout): two real, safe fixes landed, one plausible
approach was tried and reverted after visibly breaking rendering.
`lander.pitch/roll/yaw` being provably always 0 (see above) means
`WorldToDisplay`'s whole 9-term-per-axis rotation matrix multiply
algebraically collapses to a pure identity transform - an EXACT
simplification (not an approximation), worked out by hand and left in a
comment. Wasn't enough alone. Distance-based culling in `DBPlot` (skip the
expensive projection pipeline for world lines beyond some radius, wrap-
aware so it wouldn't incorrectly cull terrain visible via the world's own
wraparound) was tried next and looked reasonable, but the user immediately
confirmed it visibly broke rendering (sparse, gappy terrain) even at a
generous radius - investigated and understood why rather than just
retuning the number: this renderer's perspective divide has NO natural
far-clip behavior, distant points converge toward the vanishing point and
stay visible (compressed), so a hard distance cull removes exactly the
far-but-legitimately-visible terrain the algorithm is designed to keep
showing. Reverted outright rather than searching for a "safe" radius that
doesn't really exist for this specific rendering style. Settled on
doubling `EDGE_LENGTH` (the terrain grid's cell size) instead - a real
~4x reduction in total world line count from coarser terrain generation
density, with no rendering-logic risk at all (still one complete,
correctly-connected wireframe landscape, just chunkier features) -
confirmed via the F6 overlay dropping from solid red to green/mostly-empty
while a full flight-and-crash cycle still rendered correctly throughout.
**Worth remembering**: when an optimization can be phrased as "generate
less input data" instead of "selectively hide output", prefer the former
for a renderer whose own projection math doesn't have a natural cutoff to
exploit - it's much harder to get subtly wrong in a way that only shows up
as sparse/incomplete-looking output.

**The real dominant bottleneck, found afterward**: even a scene with
almost NOTHING drawn (just the small craft model, no terrain visible at
all) still pegged the CPU meter - directly disproving "terrain
complexity" as the cause and redirecting the investigation to the SHIM
itself. Root cause: `shim/pd_impl_context.h`'s `pd_impl_ctx_fillRect`
looped one GPU draw call PER ROW even for a plain solid color with no
stencil, drawn straight to the screen - a real, previously unnoticed
O(height) blowup on every `fillRect` call in every game using this shim
(the same class of bug already found and fixed once for `drawRect`'s
edges, session 8's own entry above, missed here because fillRect's per-
row cost "looked justified at a glance" - true for a CPU-side pixel
buffer, false for a GPU primitive that can fill a whole 2D box in one
call, exactly like `drawRect`'s own fix already proved). Fixed with a
real O(1) fast path: one `draw_filled_rectangle` call for the whole
rectangle whenever there's no pushContext target, no stencil, and no
pattern color (the only cases that genuinely still need per-row work).
This is a general shim fix, not pdxlander-specific - benefits every game
using `fillRect` for HUD/background work every frame.

**Two further real bugs found chasing a "scribble drawn outside the play
area" report, same investigation**: (1) `pd_impl_ctx_drawLine`'s
`width>1` path only ever did a cheap bounding-box REJECT against the
clip rect, never real clipping - a line with one endpoint normally on-
screen and the other thrown to a wild coordinate (an unrelated,
never-fully-root-caused near-zero-perspective-divide case in pdxlander's
own math) drew its ENTIRE unclipped rotozoomed rectangle, fanning out
past the clip rect. Fixed by clipping the segment first (the same
technique the already-correct `width<=1` path already used), padded for
line width. (2) Even after that fix, small "leftover pixels" kept
appearing to permanently accumulate at the screen edges - traced to
`pd_impl_ctx_clear()` respecting whatever clip rect happened to be
active, when real Playdate's own `clear()` is documented to
unconditionally wipe the ENTIRE display regardless of any clip rect.
Since clip-rect state persists across frames until explicitly changed,
and clear() is typically called before a game re-widens its clip rect
each frame, this shim's `clear()` was almost always running under
whatever NARROWER clip rect a PREVIOUS frame's draw pass had left active
- meaning the screen-centering letterbox margin (Vircon32's physical
640x360 screen minus Playdate's logical 400x240 area) was **never
actually cleared by anything, for the entire lifetime of any game using
this shim** - any stray pixel drawn there once, by any cause, would sit
there permanently, since nothing could ever erase it again. Fixed by
making `clear()` unconditionally clear the full screen/target, matching
real Playdate's own documented contract, regardless of clip rect or
stencil state. This was the TRUE final root cause of the "pollutes the
edges" report - the `drawLine` fix alone only ever reduced the artifact
(stopped NEW stray pixels), never eliminated it (couldn't erase OLD
ones already there) - both fixes were needed together, and this class of
bug (a `clear()` too narrow to erase its own accumulated mistakes) is
worth checking for specifically whenever a "one-time" visual artifact
seems to inexplicably persist across many frames after its apparent
cause was already fixed.

**Also worth remembering, a genuine platform/algorithm mismatch, not a
bug**: `pd_impl.h`'s thin-line (`width<=1`) diagonal rendering originally
used an O(1) single-texel rotozoom, replaced by a per-pixel-stepped O(length)
fallback in an earlier session specifically to fix visible dashing on
shallow-angle diagonals. pdxlander (a wireframe 3D renderer whose terrain
lines are almost all diagonal, spanning most of the screen) is exactly
the case that stepped fallback's own original comment predicted would
need "revisiting". Shown the actual dashing artifact directly (a
temporary build reverted to the naive rotozoom) rather than just told
about it, the user explicitly chose to keep the fast O(1) rotozoom
anyway once the two real crash/clipping-class bugs above were fixed -
dashing on shallow diagonals is a real, visible cosmetic defect, but a
much smaller cost than being told about it in the abstract without
seeing it, and the user's own judgment was to trade it for the
performance win. The exact, no-dashing stepped implementation is kept as
`pd_impl_drawThinLineStepped`, unused by default now but available for
any future caller. Worth remembering as a demonstrated case where SHOWING
a user the actual visual tradeoff (not just describing it) changed the
decision they'd have made from the description alone.

See `games/pdxlander/README.md` for the complete write-up of this whole
investigation, including every dead end (a wide reject-margin and a
NaN-aware coordinate clamp added directly inside `WorldToDisplay`, both
with zero visible effect - the real bugs were on the drawing side, not
pdxlander's own math, which is why those fixes never helped) and the
exact sequence of user-directed empirical tests (F6 CPU/GPU overlay
screenshots, the native emulator's own "On-time" readout) that narrowed
each bug down.

### Tenth real game ported and running: Znax (session 10, follow-up)

`games/znax/` — a port of [Znax](https://codeberg.org/joyrider3774/znax_playdate)
(a falling-blocks match/removal puzzle game, ~1,300 lines across `znax`/
`common`/`cworldparts`/`cselector`/`cmainmenu`/`cgametypemenu`/`gamefuncs`/
`sound`/`Pd_helperfuncs`/9 `state_*` files), the second game from
joyrider3774's catalog this session (after `games/worm`/`games/rubido`).
Verified end-to-end via scripted button input, not just static screenshots:
the two-screen skippable intro, title menu, game-type menu, Ready/Go into
real gameplay (block grid, cursor, single/multi-block selection with the
select-animation, live TIME/SCORE/LEFT status bar), a full Time-Over →
high-score-name-entry (typing a name letter-by-letter with wraparound,
confirming, the entry landing correctly in the saved table) → high-scores-
list round trip, and the credits screen.

**New dialect finding**: a macro DEFINITION using the ternary operator
fails at the `#define` site itself, even when the macro is never actually
invoked anywhere (`Pd_helperfuncs.h`'s `samplepixel`/`drawpixel` macros hit
`fatal error: character '?' is not a valid identifier start` despite being
grepped-confirmed dead code) - unlike a ternary used in ordinary code
(rejected at the USE site, established since kaesugaesu), this dialect's
preprocessor appears to tokenize/reject a macro body eagerly at definition
time. Fixed by dropping the four affected macros entirely, since a macro
body can't be rewritten to if/else the way ordinary code can. Also reused
this session: the `typedef struct X X;`/POINTER-multi-declarator/circular-
`#include` fixes established by rubido, and the `drawTextColor()`-rewrite +
`playdate->display->setOffset`→`graphics->setDrawOffset` substitution
pattern established by worm - all applied again here with no new surprises.

**Confirmed NOT needed here, unlike rubido**: `CBlock_Draw`
(`src/cworldparts.c`) already used the real, working `getTableBitmap`+
`drawBitmap` pattern for its own sprite-strip animation frames in the
ORIGINAL upstream source - `DrawBitmapSrcRec` (the same helper whose
runtime-crop approach rubido's `peg.png` needed converting away from) is
present in this game's `Pd_helperfuncs.c` too but, confirmed by grep, is
never actually called anywhere in Znax's own game logic (dead code, ported
as-is for structural fidelity). One instance down, `sokoban`/`blockdude`/
`blips` (same author, same helper file) still to be checked.

**Testing-methodology note worth remembering** (cost significant back-and-
forth this session, no shim/game bug involved at all): this game's own
two-screen intro animation (3.7s per screen, `state_intro.c`) sits ON TOP
OF the already-documented variable BIOS splash boot time, meaning the
previously-standard "wait 5-6s after canvas click" guidance was
insufficient here specifically - an early button press lands on the intro
screen instead of the title screen, and since intro only responds to
A/B (not direction keys), this produces a cascading, hard-to-read chain of
"off by one screen" results that looked at first like real state-machine
bugs (a Highscores nav landing on a fresh game screen, a Credits nav
landing on the game-type menu) but were entirely explained once the
intro's real total duration was accounted for. **Second, separate,
also-not-a-bug finding from the same investigation**: `CMainMenu`'s
selection index persists across title-screen visits within a session
(matches upstream, `CMainMenu_Create()` only sets it once at game start) -
a test script assuming "returning to title always resets to item 1" will
miscount its own navigation and land on the wrong menu item. **Third,
genuinely separate, real finding**: overwriting `WebBuild/game.v32` on disk
was NOT enough to make a re-verification test see a freshly rebuilt ROM's
behavior even with `page.setCacheEnabled(false)` and a brand-new,
never-before-used server port - `curl` confirmed the server was serving
the correct fresh bytes throughout, so this wasn't HTTP caching at all;
root-caused instead to editing the WRONG source location for a temporary
test hack (`state_readygo.c`'s `ReadyGoInit()` sets `Timer` first, but
`state_game.c`'s own `GameInit()` - called immediately after, when
`GameState` advances to `GSGameInit` - unconditionally re-sets `Timer`
again from its OWN hardcoded 300/150, silently overwriting the edit before
it was ever drawn). Not a bug - upstream's own original design redundantly
sets `Timer` in two places - but a good reminder that an edit producing
zero visible effect after a confirmed-fresh rebuild deserves a search for
a SECOND write to the same variable before suspecting the build/deploy
pipeline itself.

### Eleventh real game ported and running: Playdoban / Sokoban (session 10, follow-up) - a new embedded-ROM level-pack technique, and a real user-reported crash fixed

`games/sokoban/` — a port of [Playdoban](https://github.com/joyrider3774/sokoban_playdate)
(a Sokoban puzzle game, ~5,100 lines), the third game from joyrider3774's
catalog this session. The biggest, most complex port so far - a level
editor, dynamic multi-pack file scanning, crank support, an undo history.

**Scope decision, surfaced to the user before starting**: the level editor
and dynamic (runtime-added) level-pack loading both depend on a real
filesystem this platform doesn't have (CLAUDE.md point 3) - both were cut.
**Level packs themselves were explicitly NOT reduced to one**, per direct
follow-up instruction - all 18 real, unmodified upstream `.sok` packs are
baked into the ROM and browsable exactly like upstream's own dynamic list.

**New, general, reusable technique found this session**: this dialect's
`embedded int[N] Name = "path.bin";` directive (VIRCON32_C_DIALECT.md
§16.4/§3 - reads a file into ROM at compile time, zero RAM) is the right
tool for baking large read-only text/data, not a giant literal `int[]`
initializer (works, but costs real RAM and bloats compile time - an early
draft this session tried that first). The file must be exactly `N*4` bytes
(one 4-byte word per element); `tools/gen_levelpacks.py` (new) converts
source text into that format. This whole approach - and the exact
conversion technique - was found by checking a real, already-shipped prior
solution to the identical problem: `C:\github\sokoban_vircon32` (a native,
non-Playdate Vircon32 Sokoban port by the same author), whose own
`assets/convert_file.py` does the same one-word-per-character conversion,
confirmed correct by that project's own working ROM. Worth remembering
generally: when porting into an ecosystem with prior real, shipped work
solving a similar problem, checking for it directly can save significant
reinvention.

**New dialect findings**: a `*/` sequence inside a comment's PROSE (not
code) still closes the comment early - a header comment listing
`GetString*/AskingGetString` (two symbol names separated by `/`, no space
before the `/`) silently ended the block comment right there, turning the
rest of the file into live code; the resulting compile error surfaced many
lines later on an unrelated token, making the real cause non-obvious until
grepped for directly. `strstr`/`strchr` don't exist in this dialect's real
`string.h` at all (confirmed against the actual headers) - hand-rolled,
again reusing `sokoban_vircon32`'s own real implementations.
`SomeStruct* field = 0;` (bare integer zero) fails ("cannot assign int to
const-qualified struct X*" - a misleading error message, nothing here was
actually `const`) - needs `NULL`, not `0`.

**Real shim fix**: same class of bug as rubido's `peg.png` - `CWorldPart`'s
Player (16-frame)/Box (2-frame) sprite-strip animations used the broken
`DrawBitmapSrcRec()` runtime-crop trick; fixed by registering both as real
`LCDBitmapTable`s and adding a second `ImageTable` field to `CWorldPart`,
used only for the two types that are ever actually animated - every other
type (Floor/Wall/Spot/Empty, genuinely single-frame) was already fine even
under the old broken behavior and needed no change.

**Real bug found and fixed, matching a live user-reported crash**:
"selecting a locked level shows the dialog, then CPU halts" - root-caused
by CODE REVIEW (not reproduction, per the user's own explicit request) to a
genuine stack-buffer overflow: `StageSelect.c`'s local `Tekst` buffer was
`int[100]`, but the "level not unlocked" dialog message is 121 characters -
this dialect has no bounds checking at all, so every `strcpy`/`strcat`/
`appendInt` call past the buffer's end silently corrupted adjacent stack
memory (plausibly the return address, matching the exact crash signature
reported). A second, latent overflow (a level's title+author line, up to
129 chars) existed in the same undersized buffer. Fixed by enlarging it to
300, matching every other message buffer's own generous headroom elsewhere
in this game. **Worth remembering as a debugging technique**: when a crash
report names a specific, reproducible trigger and the user explicitly asks
for a code read instead of empirical reproduction, checking format-string/
message lengths against their destination buffer's declared size is a fast,
reliable way to find this whole bug class (also matches this project's own
established pattern of buffer-overflow bugs being invisible in a first pass
and only found once specifically measured against - see any prior
`formatString`-replacement port's own buffer-sizing notes).

Also baked, not left to the BIOS-font fallback: the game's own three real
`Roboto-Black` fonts (12/16/24pt), using the real `.fnt`/glyph-table PNG
assets already prepared in this project's own `Playdate_Api_SDL2` reference
copy for this exact game - confirmed the `.fnt` format is plain UTF-8 text
(`<char><TAB><width>`), not Panic's proprietary binary format. The 16pt/24pt
glyph tables needed cropping to 6 rows to fit under Vircon32's 1024px max
texture dimension, the same real constraint already documented for
`games/playing-with-blocks`' own font.

### Real bug fixed: Worm's cave/tunnel walls were invisible (session 10, follow-up)

User report: "in worm the cave of the level is not visible." Root cause was
the already-documented (session 10) shim limitation: `kColorGrey2` (2/8
bits set) majority-votes to solid BLACK on the GPU pattern-fill path, on
this game's already-black background - collision-correct but 100%
invisible. Rather than build real per-pixel dithering into the shim (would
cost one GPU draw call per pixel for a pattern this sparse - the same
O(width) blowup class already fixed once for real elsewhere), fixed at the
user's own direction by switching `Worm.c`'s `drawTunnel()` from the
`kColorGrey2` pattern to plain `kColorWhite` - simple, solid, clearly
visible against the black background. Verified visually: the cave's jagged
top/bottom walls now render as clear white shapes. `kColorGrey3`
(obstacles) was untouched - already visible, not part of the report.

### Twelfth real game ported and running: Formula 1 Game & Watch (session 11)

`games/formula1/` — a port of the real, previously-unmodified
[formula1_playdate](https://github.com/joyrider3774/formula1_playdate)
source (a Playdate remake of the Nintendo Game & Watch "F1" handheld - dodge
oncoming cars by switching between 3 lanes; ~500 lines once the excluded
`scoresubmit/` subsystem is set aside). Verified working end-to-end on the
first real build (no compile-error iteration needed beyond one include-path
fix caught immediately) via the WebEmulator+Puppeteer workflow: the
Game & Watch-style bordered title board, the attract-mode flashing demo, and
real interactive gameplay - lane changes via D-pad moving the player car
between all 3 lanes, enemy cars advancing down the road each tick, and a
real collision correctly producing an "X" lives-lost marker plus updated
score/hi-score digits via the `lcdfont` bitmap-table numerals.

**Explicit scope cut, per direct task instruction**: upstream's
`src/scoresubmit/` (QR-code generation + HMAC-SHA1 + base64, for submitting
a hi-score to an online leaderboard) was not ported at all - no network
hardware and no QR-scanning device on this platform to make it meaningful.
The two call sites that led into it (`game.c`'s `initGameOver()` and
`gameOver()`'s QR-panel-drawing block) were turned into safe no-ops rather
than deleted outright, matching the instruction to leave the UI entry point
safe rather than dangling. Full reasoning in `games/formula1/README.md`.

**A real, already-shipped prior-art project checked BEFORE writing any
conversion, per the user's own mid-task steer**:
[formula1_vircon32](https://github.com/joyrider3774/formula1_vircon32) (
`C:\github\formula1_vircon32`), a native (non-Playdate) Vircon32 port of
this same game by the same author - the `sokoban_vircon32`-to-`games/sokoban`
relationship, but for this game. Its `src/texture.h` confirmed the exact
grid shape needed BEFORE writing `src/vircon_assets.c`: `bigfont-table-24-
24.png`/`lcdfont-table-8-8.png` are single-COLUMN sprite strips (image
width equals one cell's width), and its own `newTexture()` calls
`define_region_matrix(...,1,numFrames,0)` (1 column x numFrames rows) for
the IDENTICAL source PNGs this port also bakes - confirmed by inspection
that both fit under Vircon32's 1024px max texture dimension outright (984
and 328 respectively), needing no grid-reflow at all. Everything else about
the native project (its own from-scratch 640x360-native coordinate system,
its own extra "start"/"gameover" stinger sounds not present upstream) was
deliberately NOT reused - it's a different game built around the same
assets, not the actual thing this task asked to port; this port follows the
real upstream Playdate source's own 400x240 layout and `printfuncs.c` tile
mapping throughout.

**New/reinforced dialect findings**:
- **The `src/pd_api.h` local-redirect-shim requirement, hit directly rather
  than known in advance**: every upstream `.c`/`.h` file does a bare
  `#include "pd_api.h"`. The FIRST build attempt hit exactly the predicted
  failure (`cannot open include file "pd_api.h"`, from `src/commonvars.h`)
  before checking that every other port in this project already carries an
  identical one-line `src/pd_api.h` redirect (`#include
  "../../../include/pd_api.h"`) for the exact same reason - nested quoted
  `#include`s resolve relative to the INCLUDING file's own directory, so a
  bare filename with no local copy in that directory fails once the file is
  `#include`d from elsewhere (this amalgamation's own top-level `main.c`).
  Worth remembering as a checklist item for the START of any future port,
  not a fix to discover mid-build each time.
- **Crank support is a real, working control path here, not a documented
  gap** - the first game in this project's catalog to actually exercise
  `pd->system->isCrankDocked()`/`getCrankChange()` as gameplay-relevant
  input (lane-change-by-crank-rotation) rather than leaving it untouched;
  both are genuinely real on this shim (simulated via the L/R shoulder
  buttons, `shim/pd_impl_sys_extra.h`), confirmed by reading the shim
  source before assuming a cut would be needed.
- Every other conversion was a already-cataloged class of change from prior
  ports: `unsigned int`→`int`, `const char*`→`int*`, POINTER multi-
  declarators split (`LCDBitmap* Player, Enemy, Background;`, no repeated
  `*`), angle-bracket includes dropped, `&function` for callback
  assignment, `formatString`-style variadic calls rewritten to a fixed
  string + a separate single-string `logToConsole` (savestate.c notably
  needed ZERO such rewrites - every one of its error/log calls already took
  a single fixed or dynamic string with no `%`-formatting to begin with),
  float-literal `f`-suffixes dropped.

**Faithfully preserved, not "fixed"**: `savestate.c`'s `encrypt()` XOR-
obfuscates save data via `*((unsigned char*)(data)+i) ^= key[...]` in real
C - ported using the exact same word-pointer-cast conversion
(`*((int*)(data)+i) ^= key[...]`) `games/waternet/src/savestate.c` already
proved correct in an earlier session for an almost byte-for-byte identical
upstream design. This turns the cipher from byte-wise to word-wise, which
has zero practical consequence here (every field it's ever called on is
already word-sized, and the "encryption" only ever round-trips through this
shim's own memory-card format, never a real Playdate device) - not
independently re-verified with a fresh native-emulator memcard probe for
THIS game specifically, since the WebEmulator can't exercise real
persistence at all; confidence here rests on code-parity with waternet's
already-proven conversion, not a new dedicated test.

### Twelfth real game ported and running: Blips (session 10, follow-up) - reusing a native sibling port's proven level data instead of re-deriving it

`games/blips/` — a port of the real, previously-unmodified
[blips_playdate](https://github.com/joyrider3774/blips_playdate) source (a
Sokoban-style puzzle game with exploding dynamite, player-only-pushable
boxes, and dollar-coin collecting - a remake of the DOS Bips/Bips Gold/Bips
Platinum games by Bryant Brownell, ~2,600 lines across 16 files), the fourth
game from joyrider3774's catalog this session (after `games/worm`/
`games/rubido`/`games/znax`/`games/sokoban`). Verified working end-to-end via
scripted Puppeteer button input: the 3-screen skippable intro, a 5-item title
menu (Play/pack-switcher/Options/Instructions/Credits), cycling all 4 real
level packs by name, stage select, real gameplay in both a single-player
pack ("Bips") and a two-player pack ("Bips Gold (2P)", both player sprites
visible and moving correctly), Options, the real Instructions screen (icon
legend matching the sprite art exactly), and Credits.

**The coordinator's mid-task instruction to check for a native sibling port
FIRST paid off directly, more than for any prior game this session**:
`C:\github\blips_vircon32` (a real, shipped, native non-Playdate Vircon32
port of this exact game, same author) turned out to already have solved the
two hardest parts of this port outright, not just adjacently:

1. **Identical tile-type-ID mapping** between `blips_playdate/src/Defines.h`
   and `blips_vircon32/src/Defines.h` (`IDEmpty=1` .. `IDExplosion=14`,
   confirmed by direct diff) - meaning the same numeric bytes mean the same
   tiles on both a from-scratch native build and this Playdate-shim build.
2. **Already-converted, already-shipped level data in a format this
   dialect's `embedded` directive bakes directly**: `blips_vircon32/src/
   Levels.h` embeds one `.lev` file per level (69 total across 4 packs) -
   each a flat `(type,x,y)`-triple array padded with `(0,0,0)` sentinels,
   EXACTLY the format the real upstream `blips_playdate` source's own
   (present but unused) `CWorldParts_Save_vircon()` writes.

Given both facts held, this port **copied the 69 real `.lev` files from
`blips_vircon32/assets/levelpacks/` directly** rather than writing a new
conversion script to re-derive them from the real `.bip` text packs (the
approach `games/sokoban` needed, since ITS level format had no pre-existing
native-port equivalent to borrow) - `src/Levels.h`'s `embedded` declarations
and `CWorldParts_LoadFromLevels()` (replacing upstream's
`CWorldParts_LoadFromLevelPackFile`) are adapted directly from
`blips_vircon32/src/Levels.h`/`CWorldParts.h`'s own already-proven code.
**Worth remembering as the clearest evidence yet for the general lesson**:
when porting into an ecosystem with prior real, shipped work solving a
similar (here, IDENTICAL) problem, checking for it before writing new
conversion tooling can turn a multi-step "parse the real format, write a
Python script, verify the output" job into a straight file copy.

**Same scope decision as `games/sokoban`, one step further**: the level
editor (`LevelEditor.c`/`LevelEditorMenu.c`/`CSelector.c`/`LevToBip.c`,
`GetString`/`AskingGetString`, `SearchForLevelPacks()`) is cut entirely (no
filesystem to support it), matching sokoban's own already-user-approved
precedent exactly - re-confirmed, not re-litigated. All 4 real level packs
are kept, not reduced. **New trim beyond sokoban's own precedent**: since
this port loads pre-converted BINARY `.lev` level data (no `.bip` TEXT
parsing at all, unlike sokoban's still-real `CLevelPackFile_parseText`),
there is no per-level title/author/comment metadata to show - `StageSelect`
drops the per-level "title by author" status bar sokoban's own UI still has;
`Credits`/`GameFuncs.c`'s `printTitleInfo` show the real overall level
authors (from `blips_vircon32`'s own README: Bryant Brownell, Landon
Brownell, Caryn Brownell, The PocoMan Team) once, rather than a per-pack
`author:` header lookup that no longer exists. `blips_vircon32` itself
(the native sibling) made the identical simplification in its own UI,
confirming this isn't an arbitrary cut.

**New dialect finding**: comparing a menu-item callback's `void* userdata`
parameter against a typed pointer global's address directly (`userdata ==
&menuItem1`) fails outright - needs an explicit `(void*)` cast on one side.
This exact finding was already independently documented in `games/sokoban/
src/Menus.c`'s own header comment; hitting it fresh here (before checking
sokoban's fix) confirms it's a real, repeatable rule of this dialect, not a
one-off quirk of that port.

**Real shim-limitation fix, same class already found 3+ times this
project**: `CWorldPart_Draw()`'s `player.png`/`player2.png`/`box.png`/
`wall.png`/`explosion.png` sprite-strip animations used `DrawBitmapSrcRec()`
(the runtime `pushContext`+`setClipRect`+`setDrawOffset` crop trick),
broken on this shim for the same reason as `games/rubido`'s `peg.png` and
`games/sokoban`'s `player.png`/`box.png` - fixed identically, registering
all five as real `LCDBitmapTable`s and adding a second `ImageTable` field to
`CWorldPart`. **One real, previously-unnoticed upstream asset bug found
while doing this**: `explosion.png` is 127px wide, not the expected exact
`8 frames * 16px = 128px` - confirmed by direct pixel inspection to be a
1px-short PNG-export artifact (the 8th frame's real content is intact, just
missing its last column of transparent margin), not a deliberate 7-frame
strip. Fixed by padding the copied asset with one transparent column before
baking - a one-time asset edit, not a repeatable tool, since the source
won't change.

**Real infrastructure hazard found and worked around, not a game bug**: this
project's shared `WebEmulator/DesktopEmulator/WebBuild/` directory got
overwritten TWICE mid-verification-session by what must have been other
concurrent work in this same environment - confirmed by `md5sum` (the
served `game.v32`'s hash changed between two Puppeteer runs with no rebuild
of THIS game in between), and one of the two overwrites was a completely
different, unrelated game's ROM ("Play Pong" appeared on a Credits-screen
navigation test, and a separate stray run showed an unrelated "Puzzle Land"
credits screen) - a genuinely confusing false alarm before the cause was
pinned down, since both looked exactly like "the game is randomly showing
wrong content." **Fixed by serving from a private, session-local copy**
(the WebEmulator's static `Vircon32Web.{html,js,wasm,data}` build output
plus this game's own `.v32`, copied once into a scratch directory and
served from there) instead of the shared `WebBuild/` folder, with an
`md5sum` check immediately before and after each Puppeteer run to positively
confirm the served bytes matched the just-built ROM throughout - zero
further contention after switching. **Worth remembering broadly, beyond
this one port**: `WebBuild/` being a single shared mutable resource across
however many concurrent sessions/agents use this project's verification
workflow is a real, demonstrated hazard, not a theoretical one - any future
session whose Puppeteer screenshots look inexplicably wrong (especially
"shows content from a different game entirely") should check the served
ROM's hash against the just-built file's hash BEFORE spending time
debugging a false "the game is broken" trail, and should consider a private
serving directory for any verification session expected to run for a while
or interleave with other concurrent work.

Also confirmed, not newly found: every previously-established dialect
conversion class applied again cleanly with no surprises - bare `typedef
struct X X;`/`typedef struct X Y;` forward-declares → bare `struct X;`
(`CWorldPart.h`/`CWorldParts.h`/`CViewPort.h`), POINTER multi-declarators →
one `Type* name;` line each (`CWorldParts.h`'s `Player`/`Player1`/`Player2`;
a PLAIN multi-declarator, `PDButtons currButtons, prevButtons;`, needed no
change, only the pointer form fails), no `enum` at all → plain `#define` int
constants (`GameStates`), no varargs → manual `strcpy`/`strcat`/`appendInt`
throughout. `Pd_helperfuncs.c`/`.h` shrank from ~375 lines to ~30 after
grepping every real call site first and finding `drawTextColor`/
`clearDrawtextBitmapCache`/`startFade`/`handleFade`/`pattern_set_*`/
`bitmap_set_alpha*`/`logPower`/`pdDelay`/`FileExists` all dead code in the
ORIGINAL upstream source (not just broken on this shim) - same
methodology, same class of finding, as every prior port's own
`Pd_helperfuncs.c` trim.

### Twelfth real game ported and running: Blockdude (session 10, follow-up)

`games/blockdude/` — a port of [Blockdude](https://github.com/joyrider3774/blockdude_playdate)
(a block-pushing platform puzzle game, ~6,100 lines), the fourth game from
joyrider3774's catalog this session (after `worm`/`rubido`/`znax`/`sokoban`).
Verified end-to-end via scripted button input: the skippable 4-screen intro,
the title menu and all four of its items, real interactive gameplay (walk,
jump, pick up/drop/carry blocks, level-solve detection), a genuine second
bonus level pack, an options screen (music/sound + inverted-colors toggle),
and a credits dialog - all rendering and responding correctly.

**Reused a real, already-shipped prior solution wholesale, per direct
instruction to check for one first**: `C:\github\blockdude_vircon32`, a
native (non-Playdate) Vircon32 port of this exact game by the same author,
had already solved level embedding for this exact `.lev` triplet-byte
format - its own `assets/levels/{blockman,davy}/*.bin` files (real Playdate
`.lev` triplets promoted to one 4-byte word per field, zero-padded to a
fixed 50*50*3-word budget - confirmed byte-for-byte against the real
upstream `.lev` files by hand) were copied into this port completely
unmodified, needing no new conversion tooling at all - unlike every earlier
level-embedding port in this project (sokoban's `gen_levelpacks.py`,
etc.), this is the first case where the target format was already exactly
right, found by checking a real prior solution instead of re-deriving one.
`blockdude_vircon32`'s own `CWorldParts_Load(CWorldParts*, int* Level)` and
its `SPoint*[MOVEQUESIZE] MoveQue`/`SPoint*` (not by-value) move-queue
fields were also reused near-verbatim (see the two findings below).

**Scope, matching the established sokoban/znax precedent exactly**: the
level editor is cut (no real filesystem - CLAUDE.md point 3), but BOTH real
bundled level packs are kept, not just the default one - the second
"davy" bonus pack (normally only reachable by browsing packs *through* the
now-cut level-editor UI) got a brand-new "Davy Levels" main-menu entry,
replacing the old "Level Editor" slot, so it stays reachable with no editor
UI needed. Each pack tracks its own independent unlock progress. Separately
(a genuinely different kind of cut, called out explicitly as such in the
port's own README): 4 of the game's 5 real bundled visual skins were NOT
baked (only "Default") - a deliberate, documented, effort-budget call about
COSMETIC reskin content, distinct from the "never cut real game content"
level-pack rule; baking all 5 would have meant ~130 more `<texture>` ROM
entries for a purely cosmetic option.

**Two real dialect findings, both hit in code THIS port wrote itself, not
just transcribed upstream code** - worth remembering since it confirms
these rules apply just as much to fresh porting-session glue code as to
line-by-line-transcribed original source:
1. **A `*/` inside a comment's PROSE closes the block comment early** (the
   sokoban-session finding) recurred immediately in this port's own
   FIRST-DRAFT header comment (a slash-separated list of dropped constant
   names, `qsErr*/qsNotSaved/...`), turning the following prose's own
   apostrophe (`game's`) into a syntax error two lines later.
2. **A 2-word struct (`SPoint` = two `int`s) passed BY VALUE across a
   function boundary is a real compile error** (VIRCON32_C_DIALECT.md sec
   15.1), missed on first transcription because the by-value-struct rule
   is usually checked against `PDRect`/`LCDRect`-shaped real-API structs,
   not small incidental game-local ones - caught by the compiler itself.
   Fixed by matching `blockdude_vircon32`'s own already-proven fix:
   `SPoint*` (pointer, individually malloc'd per queue entry - a small,
   bounded leak matching the native port's own accepted tradeoff) instead
   of by-value, and `MoveQue` becomes `SPoint*[MOVEQUESIZE]` (an array of
   pointers) instead of an array of value structs.

**Also newly confirmed** (both already-known rules, now confirmed in code
this session wrote fresh rather than just transcribed): `unsigned int`
doesn't compile at all on this platform, not just bare `unsigned` (`int`
is the only integer type, whether or not the value is ever negative); and
array-of-pointers STRUCT MEMBERS need the same `Type*[N] Name;` declarator
top-level array-of-pointer variables need (`CWorldPart* [N] Items;`, not
`CWorldPart* Items[N];`) - confirmed against `blockdude_vircon32`'s own
already-compiling struct bodies before this port's own first compile
attempt needed to discover it independently.

**Architectural finding: the original code already had a working
non-buffered rendering path, just needed to always take it.**
`CWorldParts_Create(bool UseLevelBitmapMode)` upstream supports two real
paths - composite the whole level once into an offscreen `LCDBitmap` via
`pushContext`+`drawBitmap`, then crop-blit just the viewport window every
frame (the mode the real game always used), or draw each visible tile
straight to the screen every frame via a dirty-rect list with no offscreen
bitmap at all (`UseLevelBitmapMode=false`). The first mode can't work on
this shim (`pushContext`+`drawBitmap` of a ROM-texture source is a
documented no-op - the same limitation that already forced sokoban/
kaesugaesu's own offscreen-buffer removals), but the SECOND mode is real,
already-working, unmodified upstream code, not a rewrite - this port just
hard-codes it as the only path (`CWorldParts_Create()` takes no parameter,
`LevelBitmap` doesn't exist as a field at all, every
`if (WorldParts->LevelBitmap) { DrawBitmapSrcRec(...) }` call site is
simply gone). Worth remembering as a pattern: before writing a new
workaround for a `pushContext`/ROM-texture limitation, check whether the
UPSTREAM code already ships a working non-buffered alternative path under
a feature flag nobody happened to enable.

**UI fix, same class already established by sokoban**: every dialog/status
bar (`AskQuestion`, `DoShowDebugInfo`, the FreeView banner, the title
screen's own menu box) upstream composed a rect+`drawText` into an
offscreen bitmap via `pushContext` then `drawScaledBitmap`'d it (to support
a runtime font-scale option) - since `pushContext` doesn't support
`drawText` at all, every one of these draws directly to the screen instead
(no offscreen composition, no scale factor - the font-scale option itself
was dropped as a result, nothing left to scale). The title screen's own
menu box additionally traded an XOR-composited "notch cut into the title
art" look (`kColorXOR`/`kDrawModeNXOR`, unverified fidelity on this shim
against an already-drawn ROM-texture background) for a plain solid white
box with black border/text (the same style `AskQuestion` already uses) -
a deliberate, documented simplification, confirmed fully legible via
screenshot.

**Verification-infrastructure finding, shared with a concurrently-running
sibling port session**: `WebBuild/game.v32` is a SHARED path across
parallel sessions - a `cp` of this game's own built ROM there got
overwritten mid-verification by a different, concurrently-running port's
own build, and the resulting screenshot showed an unrelated Pong-like ROM
until caught (confirmed via `md5sum` mismatch between the built
`bin/blockdude.v32` and what was actually being served). Fixed by copying
the WebEmulator's static build files plus this game's own ROM into a
private, session-local directory and serving THAT instead of the shared
`WebBuild/`. **Worth remembering for any future session running
alongside another concurrent port**: never assume `WebBuild/game.v32` is
still your own build once another session might also be writing to it -
serve from an isolated copy, or at minimum `md5sum` immediately before
every screenshot.

### Twelfth real game ported and running: PlayPong (session 10, follow-up) — and two real, general `playdate_sprite` bugs that predate this whole project

`games/playpong/` — a port of [PlayPong](https://github.com/NightFox-CR/PlayPong)
(a two-paddle Pong clone, ~1,900 lines), the first game in this project
built on its own small custom engine ("N'gine") rather than the
joyrider3774 `Common.c`/`GameFuncs.c` pattern every prior session's ports
shared. Verified working end-to-end: N'gine splash, NightFox&Co splash,
"PLAY PONG" title menu (player-count select, points select), and real
interactive gameplay (paddles, ball physics/bounce, wall collisions,
dashed center line, scoreboard digits) - see `games/playpong/README.md`
for the full write-up.

The dialect-conversion surface was the largest pure-renaming pass of any
port so far in this project - not because any single conversion was new,
but because amalgamating `welcome.c`/`menu.c`/`pong.c` (each independently
declaring near-identical private helper names -
`Start`/`Init`/`Load`/`Create`/`Render`/`CleanUp`/`Update`/`Logic`/
`StFadeIn`/`StFadeOut`, plus `state`/`next_state`, plus several matching
`enum { STATE_IDLE, ... }` sets using the SAME names at genuinely
DIFFERENT values) into one translation unit meant every one of them needed
a unique per-module prefix (`Wel_`/`wel_`, `Mnu_`/`mnu_`, `Png_`/`png_`,
`App`/`app`) - real work, not a new dialect finding. One genuinely new-to-
this-project confirmation: **assigning a `const`-qualified value into a
non-const target is rejected here** ("discards const qualifier") even for
the most ordinary case imaginable - `mnu_time_out = mnu_MENU_TIME_OUT;`
where `mnu_MENU_TIME_OUT` is `const int` - already documented in
`VIRCON32_C_DIALECT.md` §17.1 from `crisp-game-lib`'s own porting notes,
but never actually hit by name in any prior `games/*` session; this port
hit it on nearly every module-level constant in the game (dozens of
`static const float`/`static const int8_t` values), fixed the same way the
dialect doc already recommends - drop `const` rather than thread
qualifiers through every read site.

**Two real, general bugs found in `shim/pd_impl_sprite.h` itself - not
this game's fault, and not new gaps either: both are pre-existing holes
that simply never had a game exercise them before**, found chasing two
real bug reports against this exact build (first "black screen, but sound
works", then - once that was fixed - "bitmaps drawn in the wrong place")
and root-caused by reading the shim's own source rather than guessing:

1. **`drawSprites()` never drew a sprite's plain `image` at all** - the
   file's own header comment openly said so ("Sprites WITH an `image` will
   draw nothing until bitmap support exists - documented gap"), but bitmap
   support (`pd_impl_bitmap.h`) has existed and worked for a long time by
   this session; the actual per-sprite dispatch in
   `pd_impl_sprite_drawSprites()` only ever checked
   `sprite->drawFunction != NULL`, with the `image`-only case left as a
   bare comment and no code at all. Every sprite this game creates
   (`ngn_sprite.c`'s `NGN_Sprite_Create`) only ever calls `setImage()`,
   never `setDrawFunction()` - so the entire game (every splash screen,
   the title, paddles, ball, scoreboard, win messages) rendered nothing,
   every frame, forever, while sound worked completely normally (fully
   independent of the draw path) - exactly the "sound works, nothing
   draws" signature the bug report described. **Fixed**: the dispatch now
   also takes the `sprite->image != NULL` branch (when no `drawFunction`
   is set), calling `pd_impl_gfx_drawBitmap(sprite->image, (int)bounds.x,
   (int)bounds.y, sprite->imageFlip)` - bounds are already top-left,
   matching `drawBitmap`'s own contract exactly. `pd_impl_sprite.h` now
   `#include`s `pd_impl_bitmap.h` directly (guarded) so it keeps compiling
   standalone wherever it's included without `pd_impl_all.h`.
2. **`setImage()` never auto-sized the sprite's bounds to the image's own
   dimensions** - found immediately after fixing bug 1, since every image
   now drew, but in the wrong place (a full-screen splash image showed
   only its bottom-right quarter, confined to the bottom-right quadrant of
   the screen). Confirmed against the reference `Playdate_Api_SDL2`
   implementation (`pd_api_sprite.cpp`'s own `pd_api_sprite_setImage`,
   which calls `setBounds(x - w*centerX, y - h*centerY, w, h)` right after
   assigning the bitmap - real Playdate hardware auto-sizes a sprite's
   bounds on every `setImage()` call): this shim's own `setImage` only
   ever stored `image`/`imageFlip` - `width`/`height` silently stayed at
   `newSprite()`'s `0.0` default forever unless a game separately called
   `setSize()`/`setBounds()`. With `width`/`height` both `0`,
   `getBounds()`'s own formula (`x - width*centerX`) collapses to just
   `x` - the sprite's CENTER, not its top-left - so every image sprite
   drew shifted right/down by exactly half its own size. **Fixed**:
   `pd_impl_sprite_setImage` now also sets `sprite->width = image->width;
   sprite->height = image->height;` whenever a non-NULL image is assigned
   - semantically equivalent to the reference's explicit bounds
   recomputation, since this shim's `x`/`y` already represent the
   sprite's center (updating only `width`/`height` and leaving `x`/`y`
   untouched keeps the center fixed the same way the reference's
   `x - w*centerX` / `+ w*centerX` round-trip does).

**Why neither bug was ever caught before, worth remembering generally**:
grepped every other game in this project - NONE of them call plain
`setImage()` on a sprite at all; every earlier sprite-heavy port
(`waternet`, `kaesugaesu`, `rubido`, etc.) either draws custom shapes via
`setDrawFunction`, or draws bitmaps directly through
`playdate->graphics->drawBitmap` without ever routing them through the
sprite system. PlayPong was the first port whose ENTIRE visual output is
plain `setImage()`-only sprites end to end - a genuinely different,
common, real-API-documented usage pattern that thirteen prior ports
happened to never exercise. Regression-checked clean after both fixes
(every probe/game touching `pd_impl_sprite.h` still compiles;
`setImage()`'s new code path is additive for everything else since
nothing else calls it).

**A second, separate infrastructure lesson, independently hit and fixed
the same way `blockdude`'s own session already documented above (see
that entry) while this port's own verification was still in progress**:
an early screenshot genuinely showed an unrelated "BLIPS" title screen
instead of PlayPong, from the exact same shared-`WebBuild/`-directory race
- confirmed via `md5sum` before switching to a private, session-scoped
`WebBuild` copy for the rest of this session. A second, related trap hit
on top of that one: even after fixing bug 2 above and rebuilding, a
Puppeteer re-check against the (now-private, checksum-confirmed-correct)
ROM still showed the OLD, broken (bottom-right-quadrant) bitmap position -
not a real "the fix didn't work" result, but a **stale Chrome HTTP cache**
serving the previous response body for `game.v32` across separate
`puppeteer.launch()` calls against the same `localhost` port. Resolved by
calling `page.setCacheEnabled(false)` and using a fresh port. **Worth
remembering together**: when a fix appears not to have worked, checking
"is the served ROM byte-identical to the one I just built" (md5sum, both
the file on disk AND ideally what the browser actually fetched) is worth
doing BEFORE re-reading source code looking for a mistake that isn't
there - this session hit both the "wrong ROM entirely" and "right ROM,
stale cached response" variants of this same class of false negative back
to back.

### Twelfth real game ported and running: Puzzle Land (session 10, follow-up)

`games/puzzleland/` — a port of the real, previously-unmodified
[puzzleland_playdate](https://github.com/joyrider3774/puzzleland_playdate)
source (a Playdate remake of *Daedalian Opus* for Game Boy, ~3,170 lines
across 24 files). **Verified working end-to-end**: intro screen, title
screen, the tutorial ("Old Man Speaking") dialogue with the animated fairy
sprite, the between-stage walking sequence (player sprite-strip animation,
moving clouds, a building with the level number), real gameplay (level 1's
puzzle board, block pickup/drop, HUD), Options, Password entry, and
Credits — see `games/puzzleland/README.md` for the full write-up.

**Confirmed a real, already-shipped sibling native (non-Playdate) Vircon32
port of this exact same game exists** (`C:\github\puzzleland_vircon32`, by
the same upstream author) and checking it FIRST, per direct instruction,
paid off immediately: its `commonvars.h` had already solved this port's
single hardest architectural problem - 36 levels, no filesystem on this
platform to read them from (CLAUDE.md point 3) - via one `embedded
int[Cols*Rows*36] levels` array indexed `(Level-1)*(Cols*Rows)+(X*Rows+Y)`.
This port reused that exact binary byte-for-byte (spot-checked against
upstream's own `level1.lev` CSV text before trusting it), eliminating the
`pd->file` level-loading path entirely rather than trying to shoehorn 36
files into `PD_FILE_MAX_NAMED_FILES`'s 8-file ceiling or writing a new
CSV-parsing embed tool from scratch. Worth restating from `games/sokoban`'s
own README: when porting into an ecosystem with prior real, shipped work
solving a similar (here, identical) problem, checking for it before
re-deriving a solution can save an entire category of design work.

**New build-time-asset technique, not seen in this project before -
SYNTHESIZING animation frames that never existed upstream**: unlike every
previous `DrawBitmapSrcRec`-crop fix in this project (rubido's pegs,
sokoban's Player/Box, both converting PRE-EXISTING sprite-strip frames to a
real `LCDBitmapTable`), this game's bridge-reveal effect crops a
CONTINUOUSLY GROWING window out of one static image with no frame data of
its own. `tools/gen_bridge_frames.py` (new) synthesizes the 24 needed
reveal-width frames at build time (each a full-size canvas with columns
past that frame's reveal width made transparent), laid out as a 6×4 grid
(not a 24-wide strip, which would exceed the 1024px max texture dimension)
and registered as a real table. A general technique worth remembering: a
runtime crop trick that doesn't work on this shim doesn't ALWAYS mean
"convert existing frames to a table" - sometimes there's no existing frame
data at all, and the fix is to bake new frames that don't exist upstream.

**New asset technique: rebuilding a non-ASCII-ordered font table into real
ASCII order.** Two of this game's four real bundled fonts (`Mini Sans`/
`Mini Sans 2X`) have `.fnt` files listing their glyphs in a custom,
non-alphabetical order (`space, ., A, B, T, a, b, c, ...`) rather than the
contiguous ASCII 32..126 order `shim/pd_impl_text.h`'s `registerFont()`
requires (a hard requirement, not a preference - it has no per-glyph
remapping concept at all). `tools/reorder_font.py` (new) rebuilds a
genuine ASCII-ordered glyph-table PNG by cropping each glyph from its
declared source position and re-pasting it into the correct ASCII-ordered
destination cell, rather than extending the shim - reusable for any future
port whose bundled font isn't already ASCII-ordered.

**Two real bugs found and fixed this session, both from direct user
feedback on an in-progress build - neither found by this agent's own
initial verification pass**:

1. **HUD text ("Room Number:"/"Time:") invisible during gameplay** - the
   exact same "custom registered font always draws its own baked ink color,
   ignoring the requested draw mode" limitation first documented porting
   `games/playing-with-blocks`/`games/pdxlander`, hit a third time. Upstream
   requests `kDrawModeInverted` (white text) against a black HUD strip
   (confirmed by inspecting `roombackground.png` directly - genuinely solid
   black at that location, matching `Game()`'s own `clear(kColorBlack)`);
   `setDrawMode` is real bookkeeping only on this shim (no functional
   effect on ANY draw call, text included), so the requested white text
   silently rendered in Ash's real baked color (black), on black -
   invisible. **Root-caused by direct pixel inspection of a native-
   resolution (`canvas`-clipped, not viewport-scaled) WebEmulator capture**
   - a scaled screenshot alone made the missing text easy to mistake for
   "maybe just too small to see"; the true-resolution crop showed
   unambiguous solid black with zero pixel variation, ruling that out
   before writing a fix. Fixed the same way the two prior ports fixed the
   identical problem: a white background box (sized from real
   `getTextWidth`/`getFontHeight`) drawn behind the black text.
2. **The intro screen's crossfade/mask effect was working correctly (built
   and verified first) but the user asked for it to be removed outright, in
   two successive rounds** - neither a bug, both direct simplification
   instructions after seeing review builds. Round one: `intro.c` was
   rewritten from a `pushContext`+`setBitmapMask`+`fillRect` compositing
   effect down to a plain `drawBitmap` call on a fixed timer, confirmed
   visually clean (no fade artifact) afterward. Round two: the user then
   asked to drop the intro's SECOND image entirely too - show only the
   first bitmap, then go straight to the title screen - confirmed via two
   timed screenshots (one mid-intro showing the plain first bitmap, one
   past the old second-screen's duration already showing the real title
   screen). Worth remembering alongside pdxlander's own "shown the
   tradeoff, the user's real preference differed from what fidelity-to-
   upstream alone would have kept" finding - not every faithfully-ported
   effect (or every faithfully-ported SCREEN) is wanted once it's actually
   seen running, and iterative "simplify it further" feedback across
   multiple review rounds is a legitimate, direct instruction to keep
   acting on, not a sign the first simplification missed something.

**A real shared-infrastructure hazard, confirmed independently this
session (also flagged by a sibling agent working in parallel)**: this
project's whole `C:\github\WebEmulator\DesktopEmulator\WebBuild\` directory
is a SINGLE SHARED location - copying a `.v32` to `WebBuild/game.v32` and
then screenshotting can race against another concurrent agent doing the
exact same thing for a DIFFERENT game, silently serving the WRONG ROM
(confirmed directly: two consecutive screenshots during this session showed
"Blockdude" and "Play Pong", neither of which is this game, despite having
just copied `puzzleland.v32` to that exact path moments before each one).
**Fix: serve from a private, session-local copy instead of the shared
directory** - copy the four static `Vircon32Web.*` files plus your own
`game.v32` into a scratch directory and run the static file server there,
so no other concurrent session can ever overwrite what gets fetched. `md5sum`
the file right before trusting a screenshot as an extra belt-and-suspenders
check when in doubt. Worth adding to this project's standard verification
workflow going forward, not just a one-off fix for this session - any
future port done while other agents might be running in parallel should
serve its own private copy from the start rather than discovering the
collision after a confusing screenshot.

**Other dialect findings** (full detail in the game's own README): a `*/`
inside comment PROSE closes the block comment early even without any
adjacent code, same bug class as `games/sokoban`'s own finding, hit
independently in a completely different file; `'\0'` silently parses as
the character `'0'` (not null) on this dialect - the same real, silent
miscompile risk documented in `games/waternet`'s README, hit again here in
two more places; a POINTER multi-declarator (`Type *a, *b;`) fails, same
established fix (`Type* a, b;`); comparing a `void*` menu-callback
`userdata` against a typed pointer global's address needs an explicit
`(void*)` cast, same fix already established in `games/sokoban`'s/
`games/blips`'s own `Menus.c`.

### Twelfth real game ported and running: RetroTime (session 10, follow-up) - `f`-suffix literals confirmed rejected outright, and a false-hang debugging detour worth remembering

`games/retrotime/` — a port of [RetroTime](https://github.com/joyrider3774/RetroTime)
(a collection of 8 retro arcade mini-games - Invaders/Brick Breaker/Toady/
Snakey/Bubble Buster/Block Stacker/Color Invasion/Faster Dave - playable in 3
game modes, ~12,700 lines across `CGame`/`Common`/`CImage`/`CSprites`/
`CFont`/`CAudio`/`CInput`/`CTween`/`Vec2F`/`Intro`/`TitleScreen`/
`SubScoreScreen` plus all 8 `games/CGame*` modules). The biggest port in this
project by line count. QR-code online score submission (`scoresubmit/`,
`SubScoreScreen.c`'s own QR view) cut entirely per explicit task scope, not
a technical limitation. Verified end-to-end: title screen, Select Game Mode/
Select Game screens (full description text, cursor-highlighted menus), and
real interactive Invaders gameplay (player movement, shooting, a bullet
destroying an enemy with the score bar live-updating 0 -> 10).

**A real, already-shipped native Vircon32 sibling of this exact game**
(`C:\github\retrotime_vircon32`, same author, built directly against
`video.h`/`audio.h`/`input.h`) was read and used as a structural reference
before writing any code, the same relationship `sokoban_vircon32` has to
`games/sokoban`. It had independently already solved this project's two
biggest recurring architectural problems for this exact game: (1) the
sprite-strip-cropping redesign (upstream's `SrcRect`-based `CImage`/
`CSprites` cropping doesn't work on this shim for ROM-texture bitmaps, same
class of bug already fixed once per image in `games/rubido`/`sokoban`/
`znax` - but this game has ~35 sprite sheets, the biggest instance of this
problem yet) - the native sibling's own `CImage_DrawImageFuzeTex(Texture*,
int AnimTile, ...)` redesign (draw by flat frame index into a registered
texture-region table, not by pixel rectangle) was adopted directly as this
port's own `CImage`/`CSprites` design, confirmed correct by a real prior
implementation instead of guessed at; and (2) dropping upstream's own
desktop-only "pre-scaled bitmap" cache (`CImage_LoadScaledImage` - exists
only because SDL2 blitting has no free hardware scale) entirely, since the
native sibling never had it either - Vircon32's GPU scales/rotates for free
at draw time. Also confirmed the alpha cross-fade transition is safe to
drop: the native sibling's own `CGame_StartFade` is already a no-op and
`CGame_StartCrossFade` already just changes state immediately.

**New dialect finding, not previously documented despite ~11 prior ports**:
**`f`/`F` float-literal suffixes are rejected outright** - `"bad floating
point literal"`, confirmed with a minimal one-line repro (`float x = 2.5f;`
fails to compile on its own). This game's upstream source uses `f` suffixes
on nearly every float constant; every earlier port in this project either
happened to avoid the suffix or didn't use enough float literals to trip
over it. Fixed with one project-wide regex pass
(`(\d+\.\d*|\.\d+|\d+)[fF]\b` -> the number without the suffix) across every
source file, rather than hand-editing hundreds of call sites - worth
reaching for a similar bulk regex fix immediately in any future port that
turns out to need the same mechanical strip, rather than editing file by
file. `pi` (the `math.h` macro) was hit again in a new place too
(`CSprites_quickSort`'s partition-index local, named `pi` upstream) -
already a documented trap, but a fresh reminder that any single-letter or
short local variable name should be grepped against `math.h`'s own macros
before trusting it compiles.

**A real debugging detour worth recording in full**: after Intro completed,
the title screen showed its decorative frame border but zero menu text,
frozen pixel-identical across screenshots 16s/40s/90s apart - matching this
project's own documented "silent infinite loop, no error screen" hang
signature (CLAUDE.md session 4) exactly. A real hang was chased hard
(disabling all font registration, bisecting the menu-drawing function with
interleaved `drawRect` markers) before a `getCurrentTimeMilliseconds()`-
driven moving-square marker, drawn alongside the bisection markers, proved
conclusively - by visibly moving between two screenshots 10s apart - that
the update loop had been running completely normally the *entire time*.
**There was never a hang at all.** The screen looked frozen for two
independently-boring reasons that, combined, look exactly like a stuck
program from the outside: no button was being pressed (so menu selection
genuinely never changed frame-to-frame) and the menu text was rendering
every single frame but was invisible - a registered custom font always
draws its own baked ink color regardless of draw mode (the same limitation
documented from `games/worm`/`games/playing-with-blocks`), and this game's
real bundled Roboto-Regular font assets are baked BLACK ink on transparent
(matching real Playdate's own black-on-white default), rendering completely
invisible against this game's black backgrounds. Fixed by recoloring all 7
baked glyph-atlas PNGs from black to white ink at bake time - the exact
same fix `games/worm` already used for its own font, for the identical
reason. **Worth remembering generally**: this project's own "suspect a hung
loop when a screenshot shows no visible change" heuristic is usually right
as a first suspicion, but isn't sufficient on its own to *confirm* a hang -
a cheap, decisive test (drawing something whose value changes over real
time) tells "genuinely frozen" apart from "running fine, nothing visible is
changing" far faster than bisecting for an infinite loop that was never
there.

**Two small, deliberate real-bug fixes found while porting** (full detail
in the game's own README): `CGameFrog_Draw` drew sprites BEFORE the
background upstream (every other one of the 8 games draws background then
sprites - the opaque full-screen background was silently hiding every
frog/traffic/water sprite drawn just before it) - fixed by reordering to
match every sibling game; and Block Stacker's hard-drop (B button) never
worked on real Playdate hardware at all - upstream's own `CInput.c` only
ever sets `ButBack` from `kButtonB`, never a separate `ButB` field that
`CGameBlockStacker.c` reads directly for hard-drop, despite the game's own
help text documenting "(B) for quick drop" - a real, provable upstream bug,
fixed by also setting `ButB` alongside `ButBack` in this port's `CInput.c`.

**One deliberate, documented simplification**: Pang's chain-bullet visual
uses a screenshot-capture compositing trick upstream (`pushContext`+
`drawBitmap`-of-`getDisplayBufferBitmap()`, a documented no-op on this shim
for a ROM-texture target) to hide the bullet's bottom-edge overflow: this
port just draws the bullet sprite plainly - a small cosmetic loss, no
gameplay effect.

**Asset pipeline notes**: 41 images (all registered as real
`LCDBitmapTable`s, even single-frame ones, since this port's
`CImage_LoadImage` always does a table-by-frame-index lookup); 5 sprite
sheets needed real repacking at build time to fit Vircon32's 1024x1024 max
texture dimension (`fasterdave/Character_character_*.png`'s single-column
strips up to 270x5265px, and `frog/watergrass.png`'s native 5x3 grid whose
own width already exceeds 1024px) - three needed a genuine resolution
downscale since their total pixel area exceeds the budget at any grid
shape, two fit at full native resolution with just a better-shaped grid
(`games/retrotime/tools/repack_spritesheets.py`); 7 real bundled
Roboto-Regular fonts baked from `Playdate_Api_SDL2`'s own reference copy.
**The built ROM is ~207MB** - large, but confirmed not a bug: the real
music tracks are long, full songs stored IMA-ADPCM-compressed upstream,
decoded to raw PCM at bake time (`wav2vircon`), and the real, already-
shipped native `retrotime_vircon32` sibling's own ROM (baking the identical
music) is ~222MB - this is the real cost of this game's own audio content
on this platform, not something specific to this port.

### Real shim bug fixed: system-menu confirmation dialogs could render hidden behind the still-open menu panel, plus a real blockdude dialog-position bug

**User report** (testing `games/sokoban` and `games/blockdude`): selecting
"Restart Level" from the Playdate system-menu overlay (`shim/
pd_impl_sysmenu.h`, triggered by Vircon32's own Start button - a real,
functional fake system-menu UI added in an earlier session, not part of the
real PlaydateAPI) showed the confirmation dialog, but it rendered BEHIND the
still-visible menu panel instead of on top of it.

**Root cause**: `pd_impl_sysMenu_pollNav()`'s handling of a
`PD_MENU_ITEM_NORMAL` selection fired the item's callback (which, for
"Restart Level" in both games, draws a confirmation dialog straight to the
real screen) BEFORE setting `g_pd_sysMenu_open = false`. Separately,
`pd_impl_all.h`'s `pd_impl_runFrame_all()` snapshots `wasMenuOpen` BEFORE
calling `pollNav()` specifically so a menu-closing press (Resume Game or B)
still draws the panel one more clean frame rather than vanishing abruptly
mid-frame - a deliberate, good design choice for THAT case. But since the
snapshot doesn't distinguish "closed via Resume/B" (nothing else drawn)
from "closed via a NORMAL item whose callback just drew something new"
(the confirmation dialog), that same one-more-frame redraw ran
unconditionally, painting the panel back over the dialog every time.

**Fixed**: `pd_impl_sysMenu_pollNav()` now closes the menu (and sets a new
`g_pd_sysMenu_justFiredNormalAction` flag, reset at the top of every
`pollNav()` call) BEFORE invoking a NORMAL item's callback, matching the
user's own stated mental model of the fix ("the menu needs to be hidden
already before you act on normal actions"). `pd_impl_runFrame_all()`'s
one-more-frame redraw is now gated on `wasMenuOpen &&
!g_pd_sysMenu_justFiredNormalAction` - Resume/B closes keep their clean-
close redraw (nothing new was drawn), NORMAL-item closes (with a callback
that draws new content) don't get the panel redrawn over it. This is a
general shim fix, not a per-game one - benefits every game in the project
with a system menu. Verified visually against `games/sokoban`'s "Restart
Level" item (confirmation dialog now renders cleanly on top, not hidden).

**Separate, real, blockdude-specific bug found in the same investigation**:
the user also reported the dialog looked positioned wrong even for the
Credits screen (a different code path, not the system menu at all -
`TitleScreenState.c`'s own `AskQuestion(qsCredits, ...)` call). Root-caused
by comparing against real upstream: `blockdude_playdate`'s own `AskQuestion`
builds the dialog into an offscreen 240x80 bitmap and draws it via
`drawScaledBitmap` centered at `(200 - 120*scale, 120 - 40*scale)` - for the
default scale (`1.0`, the only value left since the font-scale option was
cut along with the level editor) that's exactly `(80, 80)`, centering the
box on the 400x240 screen. `games/blockdude/src/GameFuncs.c`'s simplified
direct-draw version (avoiding the `pushContext`+`drawScaledBitmap` combo,
since this shim's context system doesn't support `drawText` while pushed
anyway) had the Y coordinate hardcoded to `40` instead of `80` - a real
transcription bug introduced while simplifying away the scaled-bitmap math,
not a deliberate approximation - drawing the whole dialog 40px too high on
screen. Fixed to the correct centered `Y=80` for both the box and its text.
Confirmed by the user directly against the rebuilt ROM. Checked every other
port with its own `AskQuestion` (`sokoban`, `blips`) for the same class of
bug - both compute their dialog position dynamically from the actual
message's line count/width (matching their own real upstream), so this was
specific to blockdude's differently-shaped (scaled-bitmap-based) upstream
implementation, not a repeatable pattern elsewhere.

### Real bug found and fixed: `games/retrotime`'s Toady water/road/grass lane background

Same bug CLASS as the `DrawBitmapSrcRec`-tagged entries above
(`games/rubido`'s `peg.png`, `games/sokoban`'s player/box sprites,
`games/znax`) — a game relying on real hardware's destination clip rect to
crop a runtime-drawn oversized bitmap down to a smaller visible window,
which this shim's `drawBitmap` can't do for a ROM-texture bitmap (bounding-
box REJECT only, never real per-pixel clipping, `shim/pd_impl_context.h`) —
but a genuinely new variant: the needed fix here is a smaller SUB-RECTANGLE
within an oversized cell, not a different whole-cell frame index.

Toady (`src/games/CGameFrog.c`, a Frogger clone) draws its water/road/grass
lane background via upstream's own "col == 0 is a hack to have less drawing
calls" trick: ONE 448x16-native-pixel `watergrass.png` cell per row,
centered on column 0's own 16px-wide slot (`CGameFrog_playerspeed` apart
from the playfield's own center) rather than the playfield's center itself.
Real hardware crops this down via a genuine clip rect inside
`DrawBitmapSrcRec`; this shim's bbox-reject-only `drawBitmap` draws the
whole oversized cell unclipped, producing an asymmetric bleed (~88px
visible into the left margin, ~8px overflow on the right, worked out
exactly from `CGameFrog_playerspeed`/`numcols`/`screenleft`) — matching the
user's own report of a garbled band bleeding off the left with the
decorative tree-border background showing through a gap on the right.

**Fix**: baked real, correctly-sized GPU regions at build time instead of
relying on runtime cropping, the same shape as the sibling fixes above but
adapted for "crop smaller," not "pick a different frame": a new
`repack_watergrass_band()` (`games/retrotime/tools/repack_spritesheets.py`)
crops all 15 native frames to exactly the 224px-wide destination window
real clipping would have left visible (`playfieldwidth` itself, since
`playerspeed`*`numcols` = 224 — computed once from those constants, not
approximated), repacked into a denser 3x5 grid to stay under Vircon32's
1024px texture limit; `vircon_assets.c`'s registration for
`graphics/frog/watergrass` updated to match (224x16 cells, 3x5 grid, same
path, same 15 logical frame indices); and the draw position recentered on
the playfield's own center (`screenleft + playfieldwidth/2`) instead of
column 0's own off-center slot, since the new cell's width now exactly
equals the playfield's.

**A second real bug, found only because the first fix's rebuild still
looked wrong on screen despite being sized correctly**: `CGameFrog_updateobjects`
unconditionally re-syncs every alive object's `spr->x` from `pos.x` every
single frame — silently undoing the one-time creation-time recenter above
before the object was ever actually drawn, snapping it straight back to
column 0's own slot. The symptom (correctly-SIZED band, still wrongly
POSITIONED) looked enough like the original bug's own signature that it
would have been easy to mistake for "the first fix didn't work" rather
than "a second, distinct bug." Fixed with a new field,
`CSpriteObject.bgBandVisible` (not in upstream, see `CSpriteObject.h`'s own
header comment) — set once at creation for the single visible per-row
object, checked every frame in the update loop to re-apply the recenter
right after the resync that would otherwise erase it.

Verified pixel-precisely via the WebEmulator+Puppeteer workflow: narrow
crops straddling the exact predicted boundary pixels (screen-space x=208
and x=432, derived from `screenleft`/`screenright` plus the shim's own
letterbox offset) show a crisp, exact transition between the lane band's
own fine dither and the tree-border background's blobbier dither, on all
four visible lanes at once and after scrolling several rows — no left
bleed, no right gap. See `games/retrotime/README.md`'s own "Real bug found
and fixed: Toady's water/road/grass lane background" section for the full
derivation and screenshots-described writeup.

**Checked, not just assumed, two adjacent hypotheses raised during this
investigation and confirmed neither applied here**: (1) upstream does NOT
pre-composite the lane background into an offscreen bitmap anywhere —
grepped `CGameFrog.c`/`CGame.c`/`CImage.c`/`CSprites.c` for
`pushContext`/`newBitmap` and found only a handful of hits, all for
unrelated global cross-fade-transition/text-color/QR-code machinery (see
`CGame_StartFade`/`CGame_StartCrossFade`'s `TexOffScreen` usage) — Toady's
own row-background drawing is a plain, uncomposited `drawBitmap`-equivalent
call every frame, confirming the region-table fix above (not a
pushContext-based pre-composite) is the right shape of fix for this
specific bug. (2) this fix touched no rotation code path at all (background
tiles never rotate, `Angle` is always 0) — a separate, still-open user
report about Brick Breaker's block-shatter rotation
(`CGameBreakOut.c:190`, `CSprites_SetSpriteRotation`) not appearing to
rotate around its own true center was checked against both
`shim/pd_impl_bitmap.h`'s `pd_impl_gfx_drawRotatedBitmap` (uses
`set_region_hotspot`+`draw_region_rotozoomed_at`, the same
already-verified pattern `probes/p10_bitmap`'s 45°-rotation test confirmed
correct) and the reference `Playdate_Api_SDL2` implementation's own
`_pd_api_gfx_drawBitmapAll` (`pd_api_gfx.cpp` — confirms real Playdate
semantics: `(x,y)` is the world position the `centerx`/`centery` pivot
should land at post-rotation, exactly what this shim's hotspot+drawing-
point mechanism already does) — no divergence found between the two, so
the shim's rotation primitive itself is not the cause of that separate
report. Left open, unresolved, for its own dedicated investigation (a
different game, a different code path, no evidence of a shared root cause
with this ticket).

### Real bug found and fixed: `drawRotatedBitmap`'s pivot was wrong for any non-origin texture region - Brick Breaker's block death-spin, resolved (session 10, follow-up)

Picks up exactly where the previous entry's "Left open, unresolved" note
ended: `games/retrotime`'s Brick Breaker block-shatter rotation
(`CGameBreakOut.c:190`, `CSprites_SetSpriteRotation`) really was swinging/
orbiting instead of spinning in place, and it really was a shim bug - the
previous session's code-comparison check (against the reference
`Playdate_Api_SDL2` implementation) was sound in principle but checked the
wrong thing: it confirmed the ALGEBRA of `pd_impl_gfx_drawRotatedBitmap`
matched real Playdate's documented `centerx`/`centery` contract, but never
actually visually verified this shim's specific GPU rotozoom draw path
across multiple angles for a bitmap whose region ISN'T at texture-space
(0,0) - the one case where the algebra's hidden assumption breaks.
`probes/p10_bitmap`'s own 45°-rotation test (the only prior rotation check
in this whole project) only ever drew a SINGLE frame at a SINGLE angle,
and that frame happened to be registered at texture origin - the one case
where this bug is invisible.

**Root cause, found via a fresh isolated probe before touching any game
code** (`probes/p25_rotatedbitmap_pivot/`, kept as a permanent regression
check): Vircon32's `set_region_hotspot()` (`video.h`) is an ABSOLUTE
texture-space coordinate, the SAME coordinate space as a region's own
`min_x`/`min_y` - confirmed both from `video.h`'s own
`define_region_topleft`/`define_region_center` (which pass `min_x`/
`(min_x+max_x)/2` straight through as the hotspot) and from the
WebEmulator's own GPU emulation source (`V32GPU.cpp`'s `DrawRegion()`:
`RelativeMinX = Region.MinX - Region.HotspotX`). `pd_impl_gfx_
drawRotatedBitmap` computed the hotspot as `bitmap->width * centerx`
alone - a region-RELATIVE 0..width offset - correct ONLY when the region's
own `minX`/`minY` is 0 (frame 0 of any strip/table, or `probes/p10_bitmap`'s
own single test bitmap - exactly why every prior check missed this). For
any other frame (nonzero `minX`, e.g. any frame past the first in a
`registerBitmapTable()` grid - precisely what an animated sprite rotates
through), the extra `(Region.MinX, Region.MinY)` offset baked into the
resulting quad coordinates gets ROTATED along with the bitmap as the angle
animates, producing a swing/orbit instead of an in-place spin. A second,
compounding bug rode along with it: the function "restored" the hotspot to
literal `(0,0)` after drawing instead of the region's own real resting
hotspot (`minX`,`minY` - matching how `define_region_topleft`/
`_matrix` registered it) - so a single `drawRotatedBitmap` call on a
non-origin region used to permanently corrupt that region's hotspot for
every LATER plain `drawBitmap`/`drawScaledBitmap` call too.

**Probe methodology**: `probes/p25_rotatedbitmap_pivot/` registers a
2-frame bitmap table (frame 0 at texture minX=0, frame 1 at minX=32 - the
exact condition needed to distinguish the bug from "looks correct"), each
frame an asymmetric marker (a black square in one quadrant + a red dot at
the true geometric center), and draws both frames at 0°/45°/90°/180° each
on top of a fixed on-screen crosshair at the SAME requested center. Pre-fix:
frame 0 stayed correctly pinned to the crosshair at every angle (the exact
reason this bug was invisible everywhere else in this project); frame 1
visibly swung to a different, angle-dependent offset from the crosshair -
an unambiguous, single-screenshot reproduction, isolated from any of Brick
Breaker's own game logic. Post-fix: both rows pixel-identical, correctly
centered at all four angles.

**Fix** (`shim/pd_impl_bitmap.h`): `LCDBitmap` gained real `minX`/`minY`
fields (the region's absolute texture-space top-left), threaded through
`registerBitmap`/`registerBitmapTable`/`loadBitmap`/`loadIntoBitmap`/
`copyBitmap` (free via its existing whole-struct `*copy = *bitmap`)/
`loadBitmapTable`/`loadIntoBitmapTable`/`getTableBitmap`'s per-frame
cache-build path - the last of which now derives each individual frame's
own `minX`/`minY` from the table's grid shape, requiring `LCDBitmapTable`
to gain a tracked `columns` field too (previously implicit/unstored).
`drawRotatedBitmap` now computes the hotspot as `bitmap->minX +
width*centerx` (not `width*centerx` alone) and restores it to
`(bitmap->minX, bitmap->minY)` afterward (not literal `(0,0)`). Pixel-
buffer bitmaps (`newBitmap`/`newBitmapTable`) get `minX=minY=0`, harmless
since `drawRotatedBitmap` already returns early for those (GPU rotozoom
only applies to ROM-texture regions).

**A second, real, sibling bug found investigating a related report in a
DIFFERENT game, same session**: the user separately reported `games/
kaesugaesu`'s title-screen logo pop-in animation looking "a bit off,"
specifically that "the letters ... should almost stay in place when their
animation happens." Grepping `games/kaesugaesu/src/` for any rotation call
found zero matches - the hotspot bug above literally cannot reach this
game, confirmed before assuming a shared cause. Investigating anyway (per
direct instruction, rather than stopping at the grep) found a real, separate
bug in the same FAMILY: `Game.c`'s `draw_title()` animates each logo
letter's pop-in via `pd->graphics->drawScaledBitmap(..., cos(t*pi/10), 1.0)`
(or the transposed Y-scale form) - and `cos()` genuinely goes negative for
part of every letter's animation cycle. `pd_impl_gfx_drawScaledBitmap` had
NO negative-scale position compensation at all, unlike its sibling
`drawBitmap` (whose own comment already explains why one is needed: "a
negative scale flips AWAY from the hotspot, so without this the bounding
box would shift instead of staying anchored at (x,y)") - so the instant a
letter's scale crossed zero, its rendered position jumped from one side of
its anchor to the completely other side, looking exactly like "swings/
drifts" instead of "scales in place." Fixed by adding the same kind of
compensation `drawBitmap` already had, generalized for an arbitrary scale
MAGNITUDE (not just `|scale|==1`, a plain flip): `pd_impl_gfx_
drawScaledBitmap` now shifts the draw position by `width * -xscale` /
`height * -yscale` whenever the corresponding scale is negative.

**Both fixes user-confirmed against real rebuilt ROMs**, not just probe
screenshots: "brick bearker is correct i checked it" and, after the
`drawScaledBitmap` fix, "it is fixed in kaesu also." Full regression sweep
(every game's `main.c` in this project's `games/` tree, every bitmap-
touching probe) recompiled clean after both shim changes - these are
general `shim/` fixes benefiting every game that rotates/scales a
non-origin bitmap table frame, not fixes specific to either game. See
`games/retrotime/README.md`'s own "Real shim bug found and fixed: Brick
Breaker's block death-spin swung/orbited instead of spinning in place"
section for the full writeup and probe details.

**Worth remembering**: this is the second time in this project a rotation/
scale bug hid specifically behind "only ever tested against a bitmap at
texture-space origin" - `probes/p10_bitmap`'s existing rotation coverage
looked adequate (it DID call `drawRotatedBitmap`, at a real angle, with a
real screenshot) right up until a probe specifically designed to vary the
one hidden variable (region position within its texture) proved it wasn't.
When a visual bug report keeps resisting an algebra-only code comparison
against a reference implementation, building a small isolated probe that
varies exactly the dimension the report is unusual along (here: "a frame
that ISN'T the first one in its table") is worth doing before concluding
the mechanism is innocent.

### Real bug found and fixed: retrotime's music silently never played, for 5 of its 9 tracks - a fourth, distinct sound bug, and NOT the still-open rapid-switching hang

User report, no further detail: "also music does not seem to work in
retrotime." Investigated fresh against all three prior real music bugs in
this project's history (looping-stops-after-one-cycle; silently-fails-to-
resume-after-a-title-screen-round-trip; the still-open, documented,
reproducible `probes/p22_musicswitch` rapid-track-switching BIOS-hang
fragility) rather than assumed to be a recurrence of any of them - it
turned out to be a genuine fourth, distinct bug, unrelated to all three.
**This is explicitly NOT the open CPU-hang issue** - no hang was observed
anywhere in this investigation (FPS stayed pinned at 60 throughout every
test, no frozen frame), so `probes/p22_musicswitch`'s own finding remains
exactly as open/unresolved as CLAUDE.md already documented it; this session
did not touch it.

**Symptom, precisely characterized before diagnosing anything**: via a
temporary on-screen debug overlay (`games/retrotime/src/CGame.c`'s
`CGame_MainLoop`, since `logToConsole` doesn't reach the WebEmulator's
browser console - see the kaesugaesu debugging entry above) showing
`CAudio_IsMusicPlaying()`/`CAudio_MusicSlotsUsed()`/
`CAudio_GetVolumeMusic()`/`CurrentGameMusicID` live, driven via the
WebEmulator+Puppeteer workflow from a private, freshly byte-verified
serving directory: the title screen's own music, plus 2 of 3 spot-checked
mini-games (Invaders, Snakey), never loaded at all (`Sl:0/12`, `ID:-1`,
not-playing, from the very first frame it could have loaded onward - not a
delayed stop). A third mini-game (Block Stacker) played correctly
throughout. Sound EFFECTS worked normally in every case, every game -
music-specific, not a broader audio-system failure.

**Root cause, confirmed by an exact count, not guessed**: `games/retrotime/
src/vircon_assets.c` makes 37 total `pd_impl_snd_registerSound()` calls (28
sound effects + 9 music tracks - already correctly documented in the game's
own README "Asset pipeline" section from an earlier session, which had no
reason to connect that count to a bug). `shim/pd_impl_sound.h`'s
`PD_MAX_SOUND_ASSETS` was 32 - a fixed-size array
(`SoundAssetEntry[PD_MAX_SOUND_ASSETS] g_pd_soundAssets`) that
`pd_impl_snd_registerSound()` silently stops filling past capacity
(`if (g_pd_soundAssetCount >= PD_MAX_SOUND_ASSETS) return;` - no error, no
log, no assert). Sound effects are registered first and all 28 fit, so the
overflow landed entirely on the 9 music entries: only the first 4 in
registration order (blockstacker/breakout/fasterdave/frog, filling the
registry's last 4 of 32 slots) actually got an entry; the remaining 5
(invaders/main/pang/ramit/snakey) silently never made it into the table,
so every later lookup for those 5 paths returns -1 forever, `CAudio_
LoadMusic()` returns -1, and `CAudio_PlayMusic()`'s own `MusicID < 0` guard
makes every future play attempt a silent, permanent no-op -
indistinguishable, from the game's own code, from "this asset genuinely
doesn't exist." This exactly explains the reproduced symptom: main/
invaders/snakey are 3 of the 5 dropped tracks; blockstacker is one of the 4
that fit. No other game in this project's ~20-game catalog registers
anywhere near 32 sounds (puzzleland, the next-largest, registers 15) -
why this went uncaught until a game this sound-asset-heavy was ported.

**Fix** (`shim/pd_impl_sound.h`, general, not retrotime-specific):
`PD_MAX_SOUND_ASSETS` raised from 32 to 64 - real headroom above
retrotime's own 37, not a bump to exactly 38, so the next sound-heavy game
doesn't silently re-trip the identical trap. The header comment at the
`#define` now spells out the whole silent-overflow failure mode, so a
future "some assets mysteriously don't work, others do" report gets
checked against this cap immediately.

**Verified with the same debug overlay and reproduction steps, after the
fix**: title screen now `Sl:1/12`/playing; fresh Invaders and Snakey runs
(previously `Sl:0/12`/not-playing) both now `Sl:2/12 ID:1`/playing; Block
Stacker (previously-working control) unchanged/still playing - confirming
the fix is additive. Re-checked 8+ seconds into Invaders/Snakey gameplay to
rule out a recurrence of the separate, already-fixed "stops after one loop"
bug - both still playing. Debug overlay removed before the final rebuild;
production `bin/retrotime.v32` rebuilt clean and re-screenshotted (title
menu + Invaders gameplay) confirming no visual regression from the
overlay's removal.

**A real infrastructure hazard hit mid-investigation, worth restating with
a new wrinkle**: a "private" scratch serving directory (following this
project's own established shared-`WebBuild/`-race workaround) was STILL
unreliable - `netstat` showed four stray `python -m http.server` processes
already bound to the chosen port from earlier, unrelated work, and the OS
silently round-robins new connections across all listeners bound to one
port. A screenshot showed an entirely different, unrelated game's intro
splash even though the correct 200MB ROM sat untouched on disk with a
verified-correct md5 the whole time - the FILE was right, the PORT was the
problem. Fixed by killing the stray listeners and moving to a freshly-
confirmed-unused port, then `curl`-verifying the actually-SERVED response
bytes (not just the file on disk) immediately before and after every
Puppeteer run for the remainder of the investigation. **Worth remembering
as a refinement of this project's existing shared-infrastructure-hazard
entries**: a scratch directory being private/session-scoped does not make
the PORT it's served on private too - stray server processes from earlier
sessions can persist indefinitely and silently intercept a fraction of
requests to a "fresh" port choice; verify served bytes via `curl`, not just
disk contents, whenever a screenshot's content looks implausible.

See `games/retrotime/README.md`'s own "Real shim bug found and fixed: music
silently never played, for 5 of the 9 tracks" section for the complete
writeup.

### Real bug found and fixed: Faster Dave's background disappeared during gameplay (session 11)

User report: "in retrotime's faster dave game the background does not
remain visible it shows very briefly and then while playing goes away."
Investigated fresh (not assumed related to the two just-finished sibling
retrotime fixes - Toady's lane-background clipping and Brick Breaker's
`drawRotatedBitmap` pivot bug - confirmed unrelated by grep before starting,
and the user separately confirmed this bug predates both of those fixes).
This turned out to be `games/retrotime`'s own bug, not a shim bug.

**The coordinator's own hunch (a `GFX_Max`/array-limit collision) was
checked first, concretely, and ruled out**: Faster Dave's own
`LoadGraphics`/`UnloadGraphics` load and free exactly 10 of `CImage_Images`'
100 slots, matched 1:1 (loaded once at game-session init, freed once at
deinit, never per-level); `CSprites_Sprites`' 400-slot pool sees ~27 live
sprites at once; the shim's own `PD_MAX_BITMAP_TABLE_ASSETS`=128 registry
cap is nowhere near retrotime's 41 `registerBitmapTable` + 7 `registerFont`
calls; and `vircon_assets.c`'s texture-ID sequence matches `retrotime.xml`'s
`<texture>` declaration order 1:1 with no collision. None of the project's
established "silent slot exhaustion" bug class applied here - a genuinely
different mechanism, confirmed by checking the actual numbers rather than
assuming the pattern repeated.

**Reproduced first, characterized before touching code**: WebEmulator+
Puppeteer, an isolated scratch serving directory on a freshly-confirmed-
unused port, `md5sum`-verified against the just-built ROM before every
screenshot (this session hit the exact same "multiple stray `python -m
http.server` processes bound to one port, silently round-robining
requests" hazard the concurrent music-registry investigation also hit -
`netstat` showed two listeners on the first chosen port; killing both and
picking a fresh one fixed it). Contrary to the report's "shows briefly,
then disappears" phrasing, the actual repro showed the background **already
fully black from the very first rendered frame** (the Ready/Go countdown)
through a full 25-second idle soak - never visible even momentarily in this
environment. Noted as a real discrepancy from the user's description rather
than smoothed over, though the root cause found fully explains permanent
invisibility (a stronger condition that subsumes a hypothetical one-frame
flash).

**Root-caused via targeted debug instrumentation directly in the game
binary** (temporary `fillRect`/`CFont_WriteText` markers injected into
`CGameFastEddy.c`/`CGame.c`, rebuilt and re-screenshotted after each
change - no spare filesystem slot or standalone probe made sense for a
one-off game-specific bug, so the game itself became the diagnostic
harness). Confirmed step by step, each against a real observed value, not
assumption: `CGameFastEddy_Draw()`'s early-return guard never triggers
during normal play; `GameFastEddy->background` is a valid GFXID whose
`LCDBitmapTable` lookup succeeds with the exact expected 400x240 size; and
the baked ROM texture itself is pixel-correct (decoded back via
`vircon2png` and visually confirmed to be the intended dithered forest/pipe
pattern). A debug marker drawn right after the real background draw but
still *inside* `CGameFastEddy_DrawBackground()` was invisible in the final
frame, while an identical marker drawn immediately after
`CGameFastEddy_Draw()` returned entirely was always visible - meaning
something within `CSprites_DrawSprites()` (called between those two points)
was painting over most of the screen. Temporarily hiding just the
floor-tile sprites made the background reappear in full immediately,
isolating the cause before reading a single extra line of code further.

**Confirmed root cause**: `CGameFastEddy_createfloors()` computes each
floor tile's draw scale from `CImage_ImageSize(spritesheet)`, then applies
upstream's own `tz.x /= 9 * 4; tz.y /= 10 / 2;` - a conversion that only
makes sense if `CImage_ImageSize()` returns a WHOLE spritesheet's native
pixel dimensions (real Playdate semantics). This port's own
`CImage_ImageSize()` doesn't work that way - every registered image is a
real `LCDBitmapTable`, and `ImageSize` already reports ONE CELL's size
directly (64x64, matching this asset's own `registerBitmapTable`
registration). Applying upstream's "shrink a whole-sheet size down to one
cell" division on top of an already-per-cell size collapsed `tz` to `(1,
12)` instead of `(64, 64)` (integer division: `64/36=1`, `64/5=12`),
inflating the horizontal scale to `125/1 = 125` instead of the intended
`125/64 ≈ 1.95`. Every floor tile (3 per row x 5 rows = 15 total) rendered
as a roughly 8000px-wide smear, which combined across all 15 blanketed
nearly the entire screen and hid the correctly-drawn background underneath
it on every single frame gameplay could render, from the first one on.
Grepped every other `CImage_ImageSize()` call site across all 8 mini-games
for the same "extra grid-division after an already-per-cell lookup"
pattern - this was the ONLY instance; every other call site (including this
same game's own key/ladder sizing) already uses the result directly,
correctly matching this port's real semantics.

**Fix** (`games/retrotime/src/games/CGameFastEddy.c` - this game's own bug,
not a shim issue, so no other game needed checking beyond the grep sweep
above): removed the two erroneous `tz.x /= 9 * 4; tz.y /= 10 / 2;` lines
from `CGameFastEddy_createfloors()` - `CImage_ImageSize` already returns
the correct per-cell size this port needs. Post-fix, `scale.x` computes to
the intended `GameFastEddy_rowfloorsizex / 64 ≈ 1.95`, sizing each floor
tile to exactly the box its own position math already assumed.

**Verified visually**: background visible from the very first Ready/Go
frame through a full 25-second idle soak (health dropped 3 -> 2 across a
real enemy collision during that window, confirming genuine ongoing
gameplay, not a frozen frame) - the dithered forest/pipe background stays
correctly visible under properly-sized floor platforms, ladders, the
player sprite, enemies, and the collectible key. All temporary debug
instrumentation removed before the final rebuild; the compiler's own
`global variables: 207` summary matches the pre-investigation baseline
exactly, confirming a clean revert with no leftover debug state.

**Worth remembering**: this is another instance of this project's own
recurring lesson (see the KaesuGaesu drawRect/perf entries, and the
retrotime music-registry entry just above) - a user-reported visual bug
that LOOKS like a rendering/timing mystery can have an entirely mundane
root cause (a stale unit-conversion assumption transplanted from real
Playdate's own `CImage_ImageSize` semantics into a port whose equivalent
function has a deliberately different, already-documented contract) once
actually measured rather than guessed at. The debug-marker "is this code
path executed, is this asset valid, is this specific value what I expect"
technique - iterating by rebuilding the real game binary with temporary
instrumentation rather than reasoning from source alone - found this in a
handful of rebuild cycles after several rounds of pure code-reading and
hand-calculation produced a plausible-looking but ultimately unconfirmed
theory; concrete, on-screen debug output settled it immediately once tried.

See `games/retrotime/README.md`'s own "Real bug found and fixed: Faster
Dave's background disappeared during gameplay" section for the complete
writeup.

### Follow-up correction: Faster Dave's floor-tile fix above was incomplete - floors no longer reached the screen edges (session 11, continued)

Direct follow-up user report on the fix just above: "in fast eddy the
floors don't draw long enough in width it seems like it no longer reaches
the edges." The first fix (deleting `CGameFastEddy_createfloors()`'s two
`tz.x /= 9*4; tz.y /= 10/2;` lines outright) correctly stopped the gross
125x-oversized smear that hid the background, but overcorrected: with the
division simply gone, `scale.x` computed to the "geometrically obvious"
but WRONG value of `~1.95` (sizing each floor tile to exactly its own
125px-wide position slot, zero overlap) - and since `numfloortilesperrow`
truncates `400/125=3.2` down to `3` whole tiles, 3 exactly-125px tiles
only cover 375 of 400px, leaving a real 25px gap at the right edge.

**Re-investigated by reading real upstream source directly**
(`CGameFastEddy.c`/`CImage.c`/`CSprites.c` in the real
[retrotime_playdate](https://github.com/joyrider3774/RetroTime) checkout,
per the coordinator's own explicit steer) rather than re-deriving scale
math from this port's assumptions alone. Real hardware's `CImage_LoadImage`
loads the WHOLE spritesheet as one `LCDBitmap` and `CImage_ImageSize`
returns that whole image's real pixel size - confirmed the real
`fasterdave/floortileset.png` genuinely is **576x640**. Upstream's `tz.x
/= 9*4` (=36) and `tz.y /= 10/2` (=5) divide that down to `(16,128)` -
`576/36` and `640/5` both landing exactly confirms 36/5 are the image's
own true column/row counts, a SEPARATE grid from the 9x10 LOGICAL tile
grid `CSprites_SetSpriteImageTiles(sprite, &spritesheet, 9, 10)`
independently crops draw frames from (confirmed via that real function's
own `tileSizeX = floor(576/9) = 64`, `tileSizeY = floor(640/10) = 64` -
which DOES match this port's own `registerBitmapTable(...,9,10,...,64,64)`
registration exactly, so that part of this port was always correct). The
floor-scale `tz` and the frame-crop `tileSize` are deliberately two
different numbers computed from the same source image two different ways
- dividing the whole sheet down to `(16,128)` instead of the `(64,64)`
crop size is precisely what makes each drawn floor tile render far WIDER
(`dstW = 64 * (125/16) = 500`) than its own 125px position slot, so that 3
heavily-overlapping 500px-wide tiles comfortably span (and safely
overshoot past, harmlessly clipped) the full 400px screen width - the
real, intended visual design, not an upstream mistake to route around.

**Corrected fix**: rather than deleting the conversion, it's reconstructed
algebraically in terms of THIS port's own already-per-cell
`CImage_ImageSize` result instead of real hardware's whole-sheet one.
Since this port's registered grid is 9 columns x 10 rows (matching the
real `SetSpriteImageTiles(..., 9, 10)` call exactly), whole width =
`cellWidth * 9` and whole height = `cellHeight * 10`, so upstream's
`wholeWidth/(9*4)` reduces to `cellWidth/4` and `wholeHeight/(10/2)`
reduces to `cellHeight*2` - no need to ever know the real whole-sheet size.
`games/retrotime/src/games/CGameFastEddy.c`'s `createfloors()` now does
`CImage_ImageSize(spritesheet, &tz); tz.x /= 4; tz.y *= 2;`, producing the
identical effective `tz = (16,128)` real hardware computes, and thus the
same `scale.x ≈ 7.8`/`dstW = 500`-per-tile behavior real Playdate hardware
actually has.

**Verified visually, both the original background-visibility fix and this
correction together**: a fresh WebEmulator+Puppeteer session (new isolated
scratch port, `md5sum`-verified) showed the background staying visible
AND the floor now genuinely spanning edge-to-edge with no gap at either
side, checked at five points across a 20-second gameplay window (0.2s,
2s, 6s, 12s, 20s) - health dropping 3 -> 2 from a real enemy collision
during that window confirms ongoing real gameplay, not a static frame.

**Worth remembering, sharpening the lesson from the entry just above**:
"remove code that looks wrong" and "find code that's actually correct"
are not the same fix, even when the first one visibly resolves the
reported symptom - the FIRST fix here genuinely did solve the reported
bug (background was visible again) and passed its own visual verification
cleanly, but was still incomplete because it never checked what specific
VALUES the deleted code was supposed to produce, only that removing it
stopped an obviously-wrong 125x explosion. Comparing against real upstream
source for the INTENDED numeric behavior (not just "does this look like a
reasonable formula") caught a second, quieter bug the first pass's own
visual check had no way to notice, since "background visible, floors
present, slightly narrower than expected" doesn't look broken at a casual
glance the way "background completely invisible" does.

### Real LCDPattern GPU-path fidelity fix, a 3-tier redesign (session 11)

User report: a fine dithered `LCDPattern` (e.g. `kColorGrey`'s own
`0xAA`/`0x55`-per-row checkerboard) rendered as flat horizontal bands via
`pd_impl_ctx_patternRowMajorityBit` - a single majority-vote color picked
per row, added during games/pdxlander's own port and, until now, the
GPU-path's only pattern-fill strategy. This was a real, general shim bug
(not one game's problem) - every game using `LCDPattern` fills was
affected. Fixed with a real 3-tier system in `shim/pd_impl_context.h`,
replacing the flat vote as the primary path everywhere it was used
(`pd_impl_ctx_hspan`/`vspan`'s pattern branches, `pd_impl_ctx_fillRect`'s
own pattern fast path) - the old majority-vote function is KEPT, but
demoted to only the rare pattern+active-stencil combination, where no
real caller in this project exercises it and a flat approximation is an
acceptable simplification.

**TIER 0 - build-time pattern atlas** (`pd_impl_gfx_registerPattern`/
`pd_impl_gfx_findPatternAtlas`/`pd_impl_gfx_drawPatternAtlasFill`, plus new
`tools/gen_pattern_tile.py`): the real, best-case answer, for any pattern
a game is willing to register once at startup - bakes the pattern's own
8x8 bit/mask cell, tiled, into a real ROM texture (same asset-baking-
bridge pattern as `pd_impl_gfx_registerBitmap`/`_registerFont`), then a
fill draws whole aligned tile instances via plain GPU texture blits -
pixel-exact, and CPU-side cost is a handful of `draw_region_at` calls
regardless of the fill's size, not per-pixel work. Not automatic for
arbitrary/dynamic patterns (this platform's now-familiar "no opcode to
create/upload a texture at runtime" wall applies here exactly as it does
to bitmaps/fonts) - a game must register each distinct pattern constant
it uses. The tile grid is anchored to the FILL'S OWN (x1,y1), not
absolute screen (0,0) - an earlier version anchored to absolute screen
coordinates (for cross-fill visual continuity, which turned out to matter
far less in practice than reliably finding an interior tile at all - see
the real bug entry below for why this mattered). Any leftover border
(unavoidable without scissor/texture-crop hardware, confirmed absent by
checking `video.h` directly - `draw_region`/`zoomed`/`rotated`/
`rotozoomed` are all single, non-repeating quads) falls to
`pd_impl_ctx_patternFillBlockTiered` - tiers 1/2, NOT
`pd_impl_ctx_patternFillBlock` itself (a real infinite-recursion bug,
found via a screenshot showing everything after the first pattern fill
silently missing - the border fallback originally routed back into the
atlas-checking entry point, which re-found the same match and recursed
forever for a fill shaped so one axis has an interior tile and the other
doesn't; fixed by extracting the tiers-1/2-only logic into its own
function with no path back into the atlas check at all).

**TIER 1 - exact per-pixel-run decomposition** (`pd_impl_ctx_patternRowRuns`/
`patternColRuns`/`patternFillRow`/`patternFillCol`): for an unregistered
pattern, walks the exact same per-pixel lookup the pushContext software
path already uses (`pd_impl_ctx_patternBit`) to find each row/column's
real contiguous runs, and draws up to `PD_PATTERN_MAX_EXACT_RUNS` of them
as exact GPU rects - pixel-exact, real texture, not an approximation.
HYBRID, not all-or-nothing: once the budget is spent, the scan reports
where it stopped and the REMAINDER (not the whole span) goes to tier 2 -
an earlier all-or-nothing version (bail the whole row to tier 2 the
instant the budget was exceeded) is what caused the "only matches when
it's a very small bar left" report below.

**TIER 2 - solid density fill** (`pd_impl_ctx_patternFillDensitySpan`): one
flat, OPAQUE grey (`make_gray`) draw matching a span's true black:white
ratio - exactly the cost of any other solid-color fillRect, not more.

**The budget tuning had a real back-and-forth, worth recording in full,
since both directions were genuine user-reported bugs, not a hypothetical
design debate**, all chasing the SAME underlying question - how big
should `PD_PATTERN_MAX_EXACT_RUNS`/`PD_PATTERN_EXACT_TALL_LIMIT` be:
1. Originally 6/16, counting runs as if patterns only ever need a handful
   TOTAL - actually far too small once corrected against how LCDPattern
   really works (a run count PER 8px TILE PERIOD, not per fill): a
   "few-run" pattern (games/retrotime's own `CGameRamIt.c` - Color
   Invasion - ships 10 real bar colors, 9 of them 4-6 runs/period) could
   only ever render exactly for LESS THAN ONE TILE before falling back -
   reported directly: "the pattern only seems to match when it's a very
   small bar left" (`CGameRamIt_drawplayfield` grows a pattern-filled bar
   up to ~200px wide as blocks fill).
2. Raised to 128 (an unqualified per-row budget) - fixed the fidelity
   complaint completely, but reintroduced the OPPOSITE real problem,
   reported just as directly: "made those games very slow... compared to
   when the bugged version was drawing horizontal lines." Root cause,
   confirmed empirically (not just theorized) via a probe reordering test:
   this GPU has a real, hard PER-FRAME PIXEL FILL BUDGET
   (`V32GPU::DrawRegion`/`ClearScreen`'s `RemainingPixels`, silently
   rejecting further draws once exhausted, confirmed directly in the
   reference emulator source) - CGameRamIt draws up to 32 simultaneous
   bars a frame, each independently able to cost up to 128 draws PER ROW.
3. This led to the tier 2 rewrite documented above (opaque single-draw
   grey, not a two-pass alpha blend) - the two-pass version (one opaque
   white pass + one alpha-blended black pass, using this GPU's real alpha-
   blending hardware, confirmed via `V32GPU::Reset()`'s own default
   blending mode and a real shipped Vircon32 project's
   `Test-BlendingModes.c`) doubled the GPU pixel cost of every density-
   tier fill for no fidelity gain, AND was found to have a SEPARATE real
   correctness bug: not idempotent - redrawing the same fill every frame
   (the normal case for any UI element, confirmed via CGameRamIt
   redrawing its whole playfield every frame) blended progressively
   DARKER forever instead of converging to a stable tone.
4. A direct user correction reframed the whole cost model: this GPU's
   pixel fill-rate genuinely isn't the binding constraint (confirmed
   empirically - GPU load stayed in the single digits throughout, even
   under heavy synthetic pattern load) - the REAL constraint is this
   dialect's per-frame CPU INSTRUCTION budget
   (VIRCON32_C_DIALECT.md section 16, ~250,000/frame), spent on CPU-side
   draw-call SETUP (`select_region`/`set_drawing_scale`/
   `draw_region_zoomed_at`, each a real function call with real per-call
   overhead in this dialect) AND on tier 1's own per-pixel SCAN cost
   (`pd_impl_ctx_patternBit`, itself a function call, once per column
   scanned). `PD_PATTERN_MAX_EXACT_RUNS`/`PD_PATTERN_EXACT_TALL_LIMIT`
   were revised down to 8/16 accordingly - still meaningfully more than
   the original 6/16... er, 6, but far cheaper than 128/32's worst case.
   Tier 0 (the atlas) is the real, intended answer for any pattern a game
   draws often enough for tier 1's CPU cost to matter at all - it removes
   essentially all per-pixel CPU work for a registered pattern.
5. Wiring tier 0 into games/retrotime's own `CGameRamIt.c` (10
   `pd_impl_gfx_registerPattern` calls, `src/games/CGameRamIt.c`'s new
   `CGameRamIt_registerPatterns()`, guarded against re-registering on
   every minigame restart) surfaced the REAL bug that led to the rect-
   anchored-tile-grid fix described above: CGameRamIt's own playfield
   bars are only ~11px tall (`GameRamIt->riblocksize`) - barely taller
   than one 8px tile - and the ORIGINAL absolute-(0,0)-anchored tile grid
   only contains a full interior tile for about HALF of all possible Y
   phases, so roughly half of CGameRamIt's 16 playfield rows got zero
   tier-0 benefit and fell entirely to tier 1's own bounded exact-run
   budget - producing a real, visible SEAM (crisp texture for the first
   ~11-16px of a bar's width, a flat grey tone for the rest), reported
   directly: "a couple of bars showing a slightly different/lighter shade
   partway along their own length." Fixed by anchoring the tile grid to
   the FILL'S OWN (x1,y1) instead of absolute (0,0) - guarantees an
   interior tile whenever the fill is at least one tile wide/tall,
   regardless of screen position, at the honest cost of losing phase
   continuity between two SEPARATE fills of the same pattern (accepted -
   the dominant real use case, per every pattern user found in this
   project so far, is one self-contained UI element at a time, never two
   abutting fills that both need to look like one continuous surface).

**Verification**: `probes/p26_pattern_fidelity/` (new) exercises all 3
tiers plus the vspan pattern fix below, hand-picked to cover fine/coarse/
registered/unregistered patterns at various sizes; re-screenshotted after
every tuning round via the WebEmulator+Puppeteer workflow
(`canvas_clip_capture.js`, native-resolution - critical for a bug that's
specifically about fine per-pixel detail, matching this project's own
established `draw_line`-dashing lesson). `probes/p24_pattern` (the
original pdxlander-era pattern probe) and games/pdxlander's own
checkerboard control panel were re-verified with no regression (both now
show a real flat grey instead of the original alternating-stripe bug).
Real-game verification against games/retrotime's Color Invasion
(`CGameRamIt.c`) via sustained real gameplay (Puppeteer-driven
move+shoot input, HUD score visibly incrementing, confirming genuine
gameplay progress, not a static screen) - after the rect-anchoring fix,
both playfield columns showed crisp, varied, per-tile-exact dither
texture across each bar's FULL length with no visible seam, at multiple
real bar lengths across a ~50s session; GPU load stayed in the low single
digits throughout, and CPU load was statistically unchanged between a
freshly-started game (bars near-empty) and one played for a while (bars
mostly full) in an earlier A/B check - i.e. this game's own already-high
baseline CPU cost (audio/physics/other minigame systems, ~207MB of real
music assets per this file's own retrotime entry) dominates its total
per-frame budget, not this shim's pattern-fill code specifically.

**Real, separate bug also fixed**: `pd_impl_ctx_vspan` never checked
`pd_impl_ctx_colorIsPattern` at all before this session - a pattern-
colored `drawRect`'s two VERTICAL edges (vspan's only caller) silently
fell through `pd_impl_solidColorToVircon`'s own unrecognized-value
default and drew solid WHITE regardless of the pattern's actual content.
Fixed with the same tiered design as hspan (real fidelity when no
stencil is active; a majority-vote fallback - new to this function, since
it never had ANY pattern handling to fall back to before - for the rare
pattern+stencil combination).

**Not fully resolved, worth recording plainly rather than glossing over**:
during this investigation, `probes/p26_pattern_fidelity` itself
(deliberately loaded with several large simultaneous pattern fills in one
synthetic frame - a heavier combined load than any real single game
screen this project has found) showed an order-dependent rendering
anomaly - two small pattern-filled rects at the very END of one frame's
draw list rendered as nothing at all, while the exact same calls moved to
the FRONT of the same draw list rendered correctly. Investigated via the
WebEmulator's F6 CPU/GPU overlay: GPU load stayed low (~7%) throughout,
ruling out the GPU pixel-budget theory that fit the earlier two-pass-
alpha-blend bug; CPU load read 100% for this specific synthetic probe.
The tier 2 single-draw fix (which also roughly halves this probe's own
CPU cost) did not fully eliminate the anomaly in this exact synthetic
probe, though real-game verification (above) found no equivalent problem.
Given real-game verification was clean, this was set aside as unresolved
after this session's own time budget - worth a dedicated follow-up
investigation (a probe-specific debug build with per-draw-call CPU-
instruction-count instrumentation, or bisecting the probe's own draw list
to find exactly which earlier call's cost correlates with the effect)
before assuming it's fully understood, rather than assumed fixed by
extrapolation from the real-game check alone.

### The 3-tier pattern fidelity system above was FULLY REVERTED (session 11, follow-up) - by direct user instruction, not abandoned quietly

After the work described above (3 tiers, a build-time atlas wired into
games/retrotime's own `CGameRamIt.c`, a rect-anchored-tile-grid fix for a
real visible seam bug, extensive real-gameplay verification showing
correct, crisp, seam-free dither texture across full bar widths at
Score:7+ in sustained real play) - the user tested it directly, repeatedly,
across several rounds, and kept reporting it still "wrongfully drawn" and
"waaayy" slower than the original bugged-but-fast band approximation, even
after this agent's own fresh, checksum-verified, cache-disabled
re-testing could not reproduce a rendering defect. Rather than continue
iterating against a report this agent could not reproduce, the user gave a
direct, explicit, final instruction: revert to the original design UNLESS
genuine CPU-cost parity could be proven, and separately, remove every
trace of the new pattern-atlas system, not just stop calling it.

**Done in full**: `shim/pd_impl_context.h`'s `pd_impl_ctx_hspan`/`vspan`/
`fillRect` pattern branches are back to calling
`pd_impl_ctx_patternRowMajorityBit`/a new small
`pd_impl_ctx_patternColumnDensity`+`pd_impl_ctx_patternMajorityColor` pair
(vspan's own pattern support - a real bug fix from earlier this session,
kept: without it, a pattern-colored `drawRect`'s vertical edges silently
draw solid white, which is a strictly worse regression than the flat-band
limitation the user explicitly asked to keep) - exactly the original
session-9/10-era single-tier majority-vote-per-row design, confirmed by
direct comparison against this file's own pre-session-11 documentation.
All tier 0/1/2 machinery (`PDPatternAtlasEntry`, `g_pd_patternAtlas`,
`pd_impl_gfx_registerPattern`/`_findPatternAtlas`/`_drawPatternAtlasFill`,
`pd_impl_ctx_patternFillRow`/`Col`/`Block`/`BlockTiered`/`BlockDensity`,
`pd_impl_ctx_patternRowRuns`/`ColRuns`/`RowDrawRuns`/`ColDrawRuns`,
`pd_impl_ctx_patternFillDensitySpan`, `PD_PATTERN_MAX_EXACT_RUNS`/
`PD_PATTERN_EXACT_TALL_LIMIT`/`PD_PATTERN_ATLAS_MAX`) was DELETED outright,
not just left unused. `games/retrotime/src/games/CGameRamIt.c`'s
`CGameRamIt_registerPatterns()`/the `Create_CGameRamIt()` call into it are
gone; `games/retrotime/retrotime.xml`'s 10 `kcolorN.vtex` `<texture>`
entries are gone; the 10 baked PNG/vtex pattern-tile assets and
`tools/gen_pattern_tile.py` (the whole tool, and the now-empty `tools/`
directory) are deleted; `probes/p26_pattern_fidelity/` (built specifically
to test the now-removed system) is deleted entirely, not left behind
testing dead code. Confirmed clean: `games/retrotime`'s rebuilt global-
variable count (207) after this revert exactly matches its count from
BEFORE any of this session's pattern-atlas work began, and both
`probes/p24_pattern` and the full `games/retrotime` amalgamation compile
clean with zero references to any removed symbol.

**Re-verified after the revert**: real sustained Color Invasion gameplay
(Puppeteer-driven, Score:14 reached) shows the ORIGINAL majority-vote
rendering behavior restored (not the 3-tier fidelity look), and CPU load
(88%) is in the same range observed throughout this whole investigation
regardless of which pattern design was active (85-100%, matching this
session's own earlier finding that games/retrotime's CPU cost is
dominated by its own baseline systems - audio/physics/other minigames -
not by pattern-fill code specifically).

**Worth recording plainly, not glossed over**: this agent's own repeated,
fresh, checksum-verified testing of the 3-tier system (including one
round specifically built to catch a frame-to-frame growth-animation
artifact, per a direct request) could not reproduce the "still wrongfully
drawn" reports at the point of reversion - real, working fixes were found
and verified along the way (the infinite-recursion bug, the two-pass-
alpha-blend performance/correctness bug, the rect-anchored-tile-grid seam
fix), each confirmed via direct screenshot evidence. Whether the
discrepancy between this agent's verification and the user's own testing
reflected a build/deployment/caching difference this agent's own checks
didn't cover, a defect specific to the user's own testing environment, or
a real remaining bug this agent's own test scenarios simply didn't
happen to trigger was not conclusively resolved before the decision was
made to revert rather than continue investigating - the user's own
explicit, repeated, first-hand testing was treated as the deciding signal
over this agent's own inability to reproduce, which is the right call
when the two are in genuine, sustained conflict and the user is the one
who has to actually be satisfied with the result. If a future session
revisits per-pixel pattern fidelity, the design/code described in the
(kept, not deleted) CLAUDE.md entry above remains a real, working
starting point - re-verify it fresh against whatever the user's own
testing setup actually is before assuming either "it works" or "it's
still broken."

### Thirteenth real game ported and running: Spaceshipment (session 11)

`games/spaceshipment/` — a port of the real, previously-unmodified,
officially shipped Playdate game **Spaceshipment** (released Nov 2024, a
gravity-based lunar-lander-style delivery puzzle across 50 real levels,
~3,000 lines across ~30 files). No native (non-Playdate) Vircon32 sibling
port of this game exists anywhere in this environment (checked first, per
established practice) - unlike most recent ports in this catalog, this was
original design work for level-embedding, planet-texture repacking, and
rock-mask pre-baking, not a reuse of prior art. **Verified working
end-to-end**: title screen (starfield, flyby sprites, a boxed "Ⓐ Play"
prompt) → level-select screen (lock icons, connecting lines, full level
name/attempt-count text) → real interactive gameplay (aiming with
direction/power modes, a live gravity-predicted trajectory preview, launch,
real physics-driven flight past a rotating-texture planet) — see
`games/spaceshipment/README.md` for the full write-up, screenshots, and
every dialect/bug finding in detail.

**No native sibling meant genuine original design work for three real
hardware constraints**, all solved with new build-time Python tooling
(`games/spaceshipment/tools/`): (1) **level data** - this shim has no
filesystem for the 50 real `.obl` level files real hardware reads via
`pd->file` at runtime, so `gen_levels.py` bakes all 50 into one embedded
ROM blob via a fixed padded per-level record layout, replicating
`level_select/levels.c`'s own cumulative-offset level-select-node-position
algorithm in Python at build time since it originally ran against
`pd->file->listfiles()`; (2) **`.rok` rock-mask level backgrounds** - 19 of
the 50 levels rasterize a polygon mask at runtime via
`pushContext`+`fillPolygon` (a documented safe no-op on this shim), so
`gen_rock_backgrounds.py` does the identical composition once at build
time with PIL instead, producing one flattened background PNG per level;
(3) **planet mass-tier textures, a real hardware-constraint finding
flagged proactively by the user mid-task**: 4 of this game's 8 planet
animation tables badly exceed Vircon32's 1024x1024 max GPU texture
dimension (the worst, "Supergiant" at mass 4800, is a native 8000x4000 =
32 million pixels, ~30x the ~1M pixel budget of one texture) - a grid
RESHAPE alone (the technique that sufficed for `games/retrotime`'s own
tall/thin sprite sheets) can't fix this since the total pixel AREA itself
is too large at any shape for the 3 worst tiers. `repack_planets.py`
repacks all 8 tables into a uniform 8-column x 7-row grid (a better shape
than the source's native 10x5 - `min(1024/8, 1024/7) = 128px` per cell vs.
only ~102px a 10-wide layout would allow), leaving the 4 already-small
tiers untouched at full native resolution and giving the 4 oversized tiers
a real, uniform 128px cell (mild ~15% reduction for the smallest of the
four, up to an unavoidable ~6.25x linear downscale for the 4800 tier).
Since the baked cell size no longer always equals the "native pixel size"
upstream's own draw logic assumed, `draw_planets.c` was rewritten to use
`drawScaledBitmap` UNCONDITIONALLY for every planet (scale computed from
the real physics-derived radius against whichever cell size was actually
baked) rather than upstream's own split exact-match/scaled-match branches -
on-screen planet SIZE stays exactly correct regardless of which
resolution got baked; only texture DETAIL is reduced for the 4 downscaled
tiers.

**PDSynth replaced with a real SamplePlayer-based module, not a placeholder
gap**: this game drives a continuously speed-modulated "rocket engine hum"
and a two-pitch UI blip through `pd->sound->synth` (placeholder-only on
this shim, a compile error to use, by original scope decision - no DSP
hardware to synthesize arbitrary waveforms at runtime). `src/utils/
enginesound.h`/`.c` (new) replaces both real call sites with this shim's
REAL SamplePlayer `setRate()`/`setVolume()`/`play(repeat)` API, driven by
two build-time-synthesized WAV assets (`tools/gen_engine_sounds.py`): an
exactly-periodic white-noise loop whose playback RATE is modulated each
physics tick to approximate "faster/rougher as the ship speeds up", and a
short reference-pitch tone reached at the UI's real two pitches via
`setRate(targetHz / referenceHz)` - a faithful reproduction of "sound
reacts continuously to live gameplay state" built on real pitch-shifted
sample playback (VIRCON32_C_DIALECT.md section 17.6) instead of a true
synth engine, extending the "bake the deterministic parts of runtime audio
synthesis" precedent `games/stellarator` established for an unrelated
game's effects.

**Crank input confirmed real, working, zero workaround needed** - this
game uses the crank as load-bearing gameplay input throughout (aim
direction/power in `level.c`, level-select scrolling in
`level_select.c`) and all of it Just Works on this shim's real simulated
crank (L/R shoulder buttons) with no call-site changes, confirmed by
reading the shim source before assuming a workaround would be needed (the
same standing instruction this project has followed since `games/
formula1` first proved real crank support).

**New dialect findings**: every nested subdirectory needs its OWN
`pd_api.h` redirect copy at the correct relative depth, not just `src/`'s
(`games/playpong` first established the general rule; this game's own
directory structure - `src/level/`, `src/level_select/`, `src/utils/`,
`src/end_credits/` - is deeper than most prior single-level `src/` ports
in this catalog, and the SAME rule applies to every cross-directory
`#include` in the game's own source, not just the `pd_api.h` redirect,
caught project-wide via a small one-shot Python fixer
(`tools/fix_includes.py`) given the volume of cross-directory includes
across ~20 files); and **`gfx->getTextWidth(NULL, ...)` does NOT fall back
to the currently-set font the way real Playdate hardware documents** -
this shim's `getTextWidth` (`shim/pd_impl_text.h`) checks `font != NULL`
directly, silently falling back to the much-narrower BIOS font metric
instead of "whatever font is currently active" - a real, previously
undocumented shim behavior gap, worth checking for in any future port
whose upstream source calls `getTextWidth`/similar APIs with a NULL font
argument expecting the real "current font" fallback.

**Two real, general shim bugs found and fixed, both via the native
emulator + `-g program` debug-symbol technique / bisection, not code
review**:

1. **Crash on entering the very first level** - `ERROR: INVALID MEMORY
   WRITE` traced into `misc.h`'s own `free()`. Bisected (disabling every
   `free()` call site in the game's own source one at a time, found via
   `grep -n "call __function_free$"` against the assembled `.asm` cross-
   referenced with `compile.exe -g`'s C-source line mapping) to
   `toasts.c`'s `toastImage` - upstream declares it with no initializer,
   relying on real C's zero-init guarantee for statics/globals, which this
   dialect does not reliably provide (the same lesson `games/pdxlander`'s
   README already documented, hit here in a completely different game and
   field, reinforcing it as a real recurring platform trap worth checking
   proactively - grep every global pointer declaration for a missing
   initializer on any future port, not just the one a crash happens to
   point at). The shim's own `freeBitmap()` correctly guards with `bitmap
   == NULL` (a real equality check, safe regardless of what NULL's actual
   value is) - but that only catches a GENUINELY-NULL pointer; a garbage
   non-NULL value sails straight through and crashes when freed. Fixed
   with an explicit `= NULL` initializer.
2. **"A huge white box hides the entire level"** - a real, general,
   previously-undiscovered gap: `shim/pd_impl_bitmap.h`'s `newBitmap()`
   only special-cases `kColorBlack`/`kColorXOR` for its initial fill -
   `kColorClear` (and anything else) silently falls back to solid WHITE,
   because this shim's plain pixel-buffer `LCDBitmap` has NO alpha channel
   at all (1 bit per pixel) unless a separate mask is explicitly attached.
   This game's own ship-trail canvas (`trail.c`'s `resetTrail()`) creates
   exactly this kind of bitmap expecting real transparency, and
   `drawBitmap()`'d the resulting solid-white 400x240 rectangle over the
   entire screen every frame - looking like "a giant white box", nothing
   about the visual symptom pointed at "the trail system" as the cause,
   found only by bisecting `drawLevel()`'s own draw calls one at a time.
   Fixed by attaching a REAL mask to the trail canvas (starts fully black
   = fully transparent, matching Playdate's own `LCDBitmap` mask
   convention already used elsewhere in this shim) and marking each
   plotted pixel visible in the mask alongside the image via one shared
   helper - plus replacing the trail's `drawLine()`/`drawEllipse()` calls
   (both a documented safe no-op while a context is pushed) with
   Bresenham-stepped points through that same helper, since only
   `fillRect` is real under `pushContext`. Worth flagging for any future
   port that creates a `kColorClear`-backed bitmap expecting real
   transparency without an explicit mask - this is a general shim gap, not
   specific to this game.

**One known, honestly-documented remaining gap, not claimed fixed**: the
in-level tutorial toast and level-select text render correctly in the
large majority of this session's verification screenshots (including the
final clean build's own screenshots), but a handful of automated test runs
during investigation showed the same toast box rendering empty/without
text at the identical game state, even with a plain `fillRect` debug probe
at the same screen position sometimes failing to appear specifically when
placed late in `drawLevel()`'s per-frame draw-call sequence (the identical
probe always worked at the very start of the same function). Not fully
root-caused in the time available - recorded as an open, possibly
intermittent rendering-order sensitivity rather than swept under the rug,
per this project's own standing "an unresolved finding is still worth
recording accurately" practice.

### Real bug found and fixed: Spaceshipment's flight-trail rendering was a genuine O(width*height)-per-frame shim cost (session 11, follow-up)

User report: Spaceshipment "is running super slowly" during real gameplay.
Profiled via the WebEmulator's own F6 CPU/GPU perf overlay - not just
eyeballed from a screenshot, but read directly through Puppeteer
(`scripts/profile_spaceshipment.js`, new: polls the overlay's own
`cpu-text`/`gpu-text` DOM elements) against REAL gameplay states (Aiming
and Flying), not a static/idle screen. Baseline: CPU pegged at a flat
**100%** in both Aiming and Flying (already 61% on the mostly-idle title
screen); GPU stayed under 10% throughout - the cost was in CPU-side work
preparing/issuing draw calls, not GPU rasterization time.

**Two leads were checked directly by stubbing each call out and
re-measuring**, not guessed at: `drawTarget()`'s 6 per-frame ellipse-arc
calls (the more obvious-looking suspect, given this shim's own documented
O(radius)-ish ellipse-arc cost) turned out to be minor - re-enabling it
alone barely moved the needle. `games/spaceshipment/src/level/trail.c`'s
flight-trail system was the real dominant cost by a wide margin: with
`drawTarget`+`drawTrajectory`+the trail system all disabled, Aiming dropped
from 100% to ~58%; re-enabling *just* the trail system alone shot it
straight back to 100%, isolating it unambiguously.

**Root cause**: `drawTrail()`'s `gfx->drawBitmap()` of a 400x240 masked
pixel-buffer bitmap (the trail canvas, itself a fix from this game's own
earlier "huge white box hides the level" bug - see that entry above)
triggers `shim/pd_impl_bitmap.h`'s `pd_impl_gfx_drawPixelBufferBitmap()` -
a real per-pixel CPU-side run-length scan across the bitmap's full
400x240 = 96,000 cells, **every single frame**, regardless of how much of
the canvas is actually mask-visible. This is a genuine, general
O(width*height) cost in this shim's own masked-bitmap draw path, with no
way to skip mostly-transparent regions faster - confirmed directly:
Aiming state (which never adds a single trail point) still paid the full
96,000-cell scan and still pegged the CPU, proving the cost is fixed
regardless of trail CONTENT. Worth flagging generally: any future game
that draws a large, mostly-transparent masked pixel-buffer bitmap every
frame will hit this same cost - the fix applied here was at the GAME
level (stop doing that), not a shim-level algorithmic improvement to the
scan itself, so the underlying shim cost is still there for any other
caller that hits the same pattern.

**Fix**: `games/spaceshipment/src/level/trail.c`'s flight trail no longer
uses a full-screen bitmap+mask at all - it's now a bounded point-list ring
buffer (`TRAIL_MAX_POINTS`=2048, oldest points age out once full) drawn
directly to the screen each frame as individual real `fillRect()` calls
(each hitting this shim's own O(1) solid-color fast path - CLAUDE.md's own
pdxlander entry). Cost is now proportional to how much trail actually
exists instead of a fixed 96,000-cell tax paid every frame regardless of
content. Real profiling also showed the new proportional-cost design still
ramping CPU load from ~73% to ~99% over just 5 seconds of sustained flight
as points accumulated every physics tick indefinitely - `addNextTrailPosition()`
was additionally decimated to every 3rd tick, giving roughly 3x the flight
duration before reaching the same accumulated point count, the same
"reduce total work while keeping the same honest visual shape" tradeoff
already used for `games/pdxlander`'s own terrain-density doubling.

**Measured result** (same F6 overlay, same real gameplay states, before
vs. after): Aiming 100% -> ~81-95% (no longer pegged at the hard cap);
Flying 100% (immediately, staying there) -> starts around 70-76% and only
ramps to ~79-88% after 5 continuous seconds (was reaching 99-100% in that
same window before the fix) - a real, substantial, directly-measured
improvement in exactly the states the user reported as slow.

**Separate real correctness bug, found while reading `pd_impl_drawLine`
during this same investigation, fixed regardless of its (minor)
performance impact**: `games/spaceshipment`'s `drawTrajectory()` drew its
gravity-predicted preview line via `gfx->drawLine(..., 2, (LCDColor)&grey50[0])`
- `grey50` a real `LCDPattern` array, not a solid color. `shim/pd_impl.h`'s
`pd_impl_drawLine()` (the width>1 rotozoomed-rectangle path
`pd_impl_ctx_drawLine` delegates to, `shim/pd_impl_context.h`) calls
`set_multiply_color(pd_impl_solidColorToVircon(color))` unconditionally,
with **zero pattern-color handling** - the pattern's raw pointer VALUE was
silently reinterpreted as if it were a solid `LCDColor` integer, rendering
as whatever undefined tint that happened to resolve to. A real,
general-shim-level pattern-aware fix (majority-vote-collapsing the whole
8x8 pattern to one flat tint for this single-rotozoomed-call primitive,
mirroring the fillRect/hspan/vspan pattern-dispatch split already
established elsewhere in `pd_impl_context.h`) was built and verified
working first, but **reverted per direct user instruction** in favor of
the simpler, established precedent: just make the affected game draw a
plain solid color instead of extending the shim's own pattern-rendering
support for a case where the game's own visual intent doesn't strictly
require the exact original dithered look (matching `games/worm`'s own
"cave walls" pattern -> solid-color simplification, see that entry above).
`games/spaceshipment/src/level/draw.c`'s trajectory line now draws solid
white directly - `shim/pd_impl_context.h` is back to its exact prior state
(confirmed via a clean recompile of `games/pdxlander` and `probes/p24_pattern`,
both real users of this exact code path, after the revert). Worth
remembering as a real, demonstrated case where a shim-level generalization
was the technically "more correct" fix in isolation, but a direct,
explicit user preference for the simpler game-level color swap - already
this project's own established default for this class of problem - is
what actually shipped; build the general fix to know it's possible and
confirm it works, but don't assume it's automatically the right call over
the simpler, already-precedented alternative.

### Real bug found and fixed, then the whole feature removed by direct user preference: Spaceshipment's rocket engine sound (session 11, follow-up)

User report: "remove the audio when the aircraift launches it also kept
playing" - the coordinator's own code reading found the exact root cause
before any testing was needed. `games/spaceshipment/src/level/level.c`'s
per-physics-tick loop called `playRocketSound()` **unconditionally** at
the bottom of every iteration, even in the SAME iteration where a
crash/target-reached branch just above had already called
`stopEngineSound()`. `stopEngineSound()` (`src/utils/enginesound.c`) sets
a `g_rocketPlaying` flag back to false; `playRocketSound()` ->
`updateEngineSound()` reads that same flag to decide whether to (re)start
playback - so the unconditional trailing call saw "not playing" and
immediately restarted the very engine sound that had just been stopped,
in the same frame, before the player ever heard the stop. Fixed by gating
the call on `gameState == kStateFlying` (and breaking the physics loop
entirely once that's no longer true, since further ticks would otherwise
keep simulating gravity on a body no longer being flown anyway).

**Immediately followed by a direct user preference overriding the fix**:
once the (now correctly behaving) engine sound was actually heard in the
real game, the user's own judgment was "i want that audio removed as it
sounds really bad" - not a bug report, a preference call once the real
tradeoff was heard, the same class of finding as `games/pdxlander`'s own
thin-line-dashing decision earlier in this file. `updateEngineSound()`
was gutted to a real no-op (not deleted) - `setupEngineSound()`/
`stopEngineSound()`/`playRocketSound()` all still compile and call
through unchanged, `g_rocketPlaying` simply never becomes `true` so
`stopEngineSound()`'s own guard makes it a no-op automatically, and no
other call site needed to change. Every other real sound in the game
(crash/win/click/launch/selection-blip) is untouched. Worth remembering
alongside the drawLine-pattern-color entry just above from the same
session: two separate findings in the same investigation both ended with
"the more thorough/faithful fix was built and confirmed working, then a
direct, explicit user instruction called for the simpler option instead"
- build the faithful version to know it's possible, but stay ready to
swap it for the simpler one the moment the user actually says so, rather
than assuming fidelity is always the goal.

### Real, general shim bug found and fixed: `drawEllipse` never honored real Playdate's "equal start/end angle = full ellipse" convention (session 11, follow-up)

Immediately after Spaceshipment's port completed, a direct user report -
"on the level select screen the circles are all drawn fully black while it
should have a thick white outline" - led to a genuine, previously-unknown
shim-level bug, not specific to this game. `games/spaceshipment/src/
level_select/draw.c`'s level nodes are drawn the obvious, idiomatic way:
`fillEllipse(...)` then `drawEllipse(..., stroke, 0, 0, lineColour)` - a
filled disc with a ring outline on top, using `startAngle=0, endAngle=0`
to mean "the whole circle", not a real 0-width arc.

**Confirmed against the reference `Playdate_Api_SDL2` implementation's own
`drawEllipseRGBASurfacePlaydate`**, which has this exact special case
spelled out in its own comment: `full_ellipse = (startAngle == 0.0f &&
endAngle == 0.0f)` ("Full ellipse... Playdate spec"), PLUS a second,
more general check collapsing ANY `startAngle == endAngle` pair (not just
both zero) to a full ellipse too. This shim's `pd_impl_drawEllipse`/
`pd_impl_drawEllipseArc` (`shim/pd_impl.h`) never implemented either case -
a zero-width angle range was taken completely literally, and
`pd_impl_drawEllipseArc`'s own `segments = max(2, ...)` floor meant it
still ran two "segments" of the resulting zero-length sweep, both landing
on the exact same single point (the ellipse's rightmost point at angle 0)
- a near-invisible single dot, not a circle outline. Since `fillEllipse`
was already correct (it always fills the whole ellipse regardless of
angle, a documented pre-existing simplification, not part of this bug), a
filled-then-outlined circle looked exactly like a plain solid disc with no
ring at all - matching the report precisely.

**Fixed** in `pd_impl_drawEllipse` (`shim/pd_impl.h`): `startAngle`/
`endAngle` within float tolerance of each other (matching the reference's
own 0.001 epsilon) are now normalized to a real `0..360` sweep before
being handed to `pd_impl_drawEllipseArc`, exactly matching real hardware's
documented behavior. This is a general shim fix, not Spaceshipment-
specific - grepped every other game in this catalog for `drawEllipse`
calls: `games/retrotime`'s one other caller (`CSprites.c`'s debug
collision-circle visualization) already passed a real `0, 360` sweep
explicitly, so it was never affected by this bug and needed no rebuild:
Spaceshipment was the only current caller actually relying on the
`(0,0)`-means-full-circle convention, but any FUTURE port using that same
idiomatic, extremely common call shape now gets correct behavior
automatically rather than silently hitting the same bug fresh.

Verified visually via the WebEmulator+Puppeteer workflow (isolated scratch
serving directory, md5sum-verified): the level-select screen's "Level 1"
node now shows a clean white ring outline around its black fill, and the
locked nodes' outlines render correctly too - both were solid black discs
before the fix.

### Real, general shim bug found and fixed: `fillPolygon` had zero pattern-color support at all (session 11, follow-up)

A direct user report against Spaceshipment's screen-transition wipe ("it
seems to be drawn solid white instead of checkered") led to a second real,
general shim gap. `pd_impl_fillPolygon` (`shim/pd_impl.h`) called
`set_multiply_color(pd_impl_solidColorToVircon(color))` completely
unconditionally - unlike fillRect/hspan/vspan, which all have at least the
majority-vote pattern approximation, fillPolygon had NONE. A pattern
color's own array pointer was silently misread as a raw color integer,
same bug class already found and fixed for `drawLine`'s width>1 path
(this same session, `games/spaceshipment`'s `drawTrajectory`) - so any
game passing a real `LCDPattern` to `fillPolygon` was getting an
undefined garbage tint, not the intended dither, and never knew it.

**Fixed** (`shim/pd_impl_context.h`): a new `pd_impl_ctx_fillPolygonPattern`
duplicates the existing scanline-fill algorithm but re-resolves the fill
color PER ROW via the same `pd_impl_ctx_patternRowMajorityBit` majority-
vote approximation every other pattern-aware primitive already uses,
dispatched from `pd_impl_ctx_fillPolygon` alongside the existing solid-
color fast path. This is deliberately NOT the same tradeoff as the
session-11 pattern-fidelity project that was fully reverted earlier this
session (see that entry's own reasoning) - that revert was specifically
about a PER-FRAME, CONTINUOUSLY-REDRAWN gameplay element where CPU cost
compounds forever; a screen-transition wipe fires for about a second, a
handful of times per play session, so the same per-row approximation
already proven affordable for every other primitive is affordable here
too. General fix - benefits any future port passing a pattern color to
`fillPolygon`, not just this game.

**A second, separate finding surfaced immediately after, root-caused via
a temporary debug-marker build rather than guesswork** (a direct,
frustrated user instruction - "stop your fucking playtesting and check
actual code for a fix if i tell you i don't see anything drawn from it
take it as truth" - correctly redirected the investigation away from more
screenshot loops and toward instrumenting the actual code path): even
with real pattern support added, the wipe still showed nothing. A debug
build with visible marker rectangles proved the new fill code was
genuinely computing valid spans and issuing real draw calls - they just
drew solid BLACK, because Spaceshipment's own `grey10` pattern
(`0x88, 0x00, 0x22, 0x00...`) is a sparse ~10%-density dither, and a
majority vote of anything that far under 50% is black on every single
row, with no exception. Black-on-black against this wipe's dark space
background is invisible - not a bug in the new fill code, an INHERENT
limit of the majority-vote technique for any low-density pattern on a
dark background. Same failure class as `games/worm`'s own `kColorGrey2`
cave-wall finding, hit again independently here. Fixed at the GAME level
(not the shim - this is a property of one specific pattern's bit density,
not a general shim gap): `games/spaceshipment/src/utils/transitions.c`'s
pattern bytes were changed from the sparse original to a real 50/50
alternating checkerboard (`0xAA`/`0x55`) - an exact 4-vs-4 tie on every
row, which `pd_impl_ctx_patternRowMajorityBit`'s own row-parity tie-break
rule turns into a genuine, visible alternating dither instead of
collapsing to one flat (and here, invisible) color.

**Worth remembering, a debugging-methodology lesson as much as a technical
one**: repeated Puppeteer screenshot attempts to catch this fast (well
under one second), state-machine-gated animation in the right frame
produced ambiguous, inconclusive results and wasted real time - a handful
of `set_multiply_color`+`draw_filled_rectangle` debug markers dropped
directly into the suspect function, checked in ONE build, gave a
conclusive, unambiguous answer (the fill code runs and draws; the color it
draws is the problem) that screenshot-timing attempts alone had not
reached. When a user reports "nothing is drawn" for a state that's hard to
reliably capture via automated input timing, instrumenting the code
directly is often faster and more conclusive than iterating on capture
timing - and when a user explicitly says to stop playtesting and read the
code, that instruction should be followed immediately, not treated as
optional given "just one more" screenshot attempt in progress.

### Audit: every other primitive checked for the same missing-pattern-support bug (session 11, follow-up)

Direct user ask, after the `fillPolygon` fix above: "can that fix we
applied to fillpolygon be applied elsewhere as well?" Audited every
`set_multiply_color(pd_impl_solidColorToVircon(color))` call site in the
shim for the same "zero pattern handling, silently reinterprets the
pattern's own pointer as a garbage color int" bug class. Result:

**Already safe** (route through `pd_impl_ctx_hspan`, which has had real
pattern handling since early on): `setPixel`, `fillTriangle`,
`fillEllipse`, `fillRect`/`drawRect` (via hspan/vspan).

**Had the exact same gap, now fixed** (`shim/pd_impl_context.h`):
- `clear()`'s screen path - it called `pd_impl_clear`/the real
  `clear_screen()` GPU command directly, a single opaque instruction with
  no per-row hook at all. Fixed by replicating clear_screen's own real
  semantics (wipe the WHOLE PHYSICAL screen, letterbox included, matching
  the pdxlander clear()-vs-clip-rect investigation from earlier this
  project) via `draw_filled_rectangle` using the same per-row majority-
  vote + consecutive-run-coalescing technique `fillRect`'s pattern fast
  path already uses.
- `fillRoundRect` - drew via a "3 rects + 4 filled circles" GPU-primitive
  decomposition with no pattern handling. Fixed with a real per-row scan
  (mirrors `fillEllipse`'s own existing per-row approach almost exactly -
  same shape, different inset formula for the straight-vs-rounded bands)
  dispatched through the already-pattern-aware `hspan`.

Both fixes are dispatch-only: solid colors keep using the exact original
fast GPU path (`clear_screen()`, or the "3 rects + 4 circles" primitives)
completely unchanged - the new per-row code only runs when
`pd_impl_ctx_colorIsPattern(color)` is actually true, so there is zero
performance impact on any EXISTING caller (grepped every game in this
catalog - none currently pass a pattern color to `clear()` or
`fillRoundRect`).

**Confirmed to still have the same gap, left UNFIXED, and why**:
`drawEllipse`'s outline/arc path, `drawRoundRect`'s outline path, and
`drawLine`'s width>1 path (this last one was only fixed at
`games/spaceshipment`'s own call site by switching its color - the shim
FUNCTION itself, `pd_impl_drawLine`, still has zero pattern handling for
any other caller). These three are all stroke/arc-based - a single
rotozoomed-region stretch or a sequence of angular arc segments, not
naturally decomposable into horizontal rows the way every fixed case
above is - giving them real pattern support would need genuinely new
geometry work (walking the stroke's own path and re-picking the tint per
segment or per short run), not a reuse of the existing hspan/row-
coalescing infrastructure. Grepped every game in this catalog for a
pattern-colored call to any of these three - none exists today, so this
is a documented, real, but currently-inert gap, not a live bug blocking
any current port. Worth closing if a future port ever needs a pattern-
colored stroke/outline/thick-line, but not attempted here since nothing
needs it yet.

### Real, general shim bug found and fixed: `lineWidth` silently ignored beyond 1px on both stroke primitives that take it (session 11, follow-up)

Direct user report against Spaceshipment's level-select circles ("the
outline... is thin... while i believe a linewidth was set"). Grepped the
whole shim for every function that actually takes a `lineWidth` parameter -
only two: `drawEllipse` and `drawRoundRect` (the `drawLine` width>1 path
was already real, unrelated). Both had the identical, previously-
documented-but-never-fixed gap.

**`drawEllipse`** (`shim/pd_impl.h`'s `pd_impl_drawEllipseArc`): every arc
segment's perpendicular thickness was hardcoded to `1`
(`set_drawing_scale(ceil(segment_length), 1)`) - `lineWidth` wasn't even a
parameter of this function. Matches `draw_primitives.h`'s own base
`draw_arc` (the Asteroids_Vircon32 technique this whole project builds
on), which has the identical hardcoded `1` - never a regression, just
never extended. Fixed by threading a real `lineWidth` through and using it
as the actual perpendicular scale dimension - the same technique
`drawLine`'s own already-proven, already-centered width>1 path uses (same
BIOS white-pixel region 256, same `draw_region_rotozoomed_at` anchored at
each segment's own start point).

**`drawRoundRect`** (`pd_impl_drawRoundRect`), found in the same audit
pass ("any other linewidth capable functions have same issue?"): same
gap, explicit in its own prior comment ("lineWidth beyond 1 not honored,
same simplification as drawEllipse"). Its 4 straight edges
(`draw_horizontal_line`/`draw_vertical_line`) and 4 rounded corners
(`draw_arc`) were all always exactly 1px. Fixed by drawing the edges as
`lineWidth`-thick filled rects centered on the rectangle's true boundary,
and the 4 corners via the now-fixed `pd_impl_drawEllipseArc` (`rx=ry=radius`)
- both centered the same way, so the straight edges and rounded corners
join up as one visually consistent thickness all the way around instead
of at two different widths.

Grepped every game in this catalog: only `games/spaceshipment`'s level-
select nodes (`stroke` 4 or 6) actually exercise `drawEllipse` with
`lineWidth>1` today; no game calls `drawRoundRect` at all yet, so that
half of the fix is purely preventive - closed now rather than left as a
landmine for a future port, same reasoning as several other "found while
auditing, not yet hit by name" fixes this session.

### Real, general shim bugs found and fixed: `getTextWidth(NULL,...)`'s missing current-font fallback, `getTextHeightForMaxWidth`'s ignored font parameter, and an embedded-NUL width-inflation bug (session 11, follow-up)

Three related text-measurement bugs, found and fixed in one pass after the
user asked to confirm/fix a shortcoming already flagged during
Spaceshipment's own port write-up.

**1. `getTextWidth(NULL, ...)`/`getFontHeight(NULL, ...)`** (`shim/
pd_impl_text.h`): real Playdate documents `font == NULL` as "use the
currently active font" - the same convention `drawText`'s own internal
call to `getTextWidth` already relied on (passing `g_pd_current_font`
explicitly). A GAME calling either function directly with `NULL` fell
straight through to BIOS-font metrics instead, silently measuring against
the wrong (usually much narrower) font. Fixed by substituting the tracked
current font at the top of both functions when `font == NULL`.

**2. `getTextHeightForMaxWidth` ignored its own explicit font parameter**
(found auditing the same code path): the shared `pd_impl_text_layout`
helper (also backing `drawTextInRect`) never took a font parameter at
all - it always measured against the GLOBAL `g_pd_current_font`,
regardless of what a caller passed in. Harmless for `drawTextInRect` (the
real API gives it no font parameter at all - always-current-font is
correct there), but wrong for `getTextHeightForMaxWidth`, whose real
signature DOES take an explicit `LCDFont*`. Fixed by threading a real
`font` parameter through `pd_impl_text_layout`; `drawTextInRect` passes
`g_pd_current_font` explicitly (unchanged behavior), `getTextHeightForMaxWidth`
passes its own (NULL-resolved) font. Verified against every current real
caller in the catalog (`pdxlander`'s `text_height()`, `spaceshipment`'s
toast code) - both always pass whatever font is already active, so this
fix changes nothing for them; it only matters for a hypothetical future
caller measuring a genuinely different font than the one currently set.

**3. Embedded-NUL width inflation** - found via a direct user screenshot
report against Spaceshipment's level-select text boxes ("draws the boxes
too long"), unrelated to fixes 1/2 above. `games/spaceshipment/src/
level_select/draw.c`'s `drawTextBox()` computes `textLen = (percentageTextVisible
* strlen(text)) + 1` - a faithful, UNMODIFIED port of real upstream's own
formula (confirmed by direct diff against `C:\github\Spaceshipment`) -
which at full reveal always reads exactly one byte PAST the real string,
landing on its own NUL terminator. Real Playdate hardware apparently
absorbs this harmlessly; this shim's `getTextWidth`/`pd_impl_text_printLenCustom`
treated ANY out-of-range codepoint (including a stray NUL) as an
unregistered-but-real character, advancing a FULL glyph-cell width for
it - inflating the measured (and drawn) box by one whole blank cell,
regardless of what text/font was involved. Fixed at the shim level
(`shim/pd_impl_text.h`, both functions) by treating a literal NUL byte as
a real terminator (zero advance, skip it) instead of falling through to
the generic out-of-range-codepoint fallback - a general fix, since any
game reading one byte past its own string (an easy off-by-one to inherit
from upstream source written against real hardware's more forgiving
behavior) could hit the identical symptom. Verified visually: the level-1
"Level 1"/"0 attempts" boxes on the level-select screen now fit tightly
around their text with just the intended small margin, no trailing blank
space.

### `pd_impl_sysmenu.h` now always draws in the BIOS font (session 11, follow-up)

Direct user request: the fake system-menu overlay (Start button, `shim/
pd_impl_sysmenu.h`) used to draw its panel text via whatever font the GAME
currently had active via `setFont()` - risking exactly the same "custom
glyph atlas draws its own baked ink color, invisible against an
unexpected background" class of bug this project has hit repeatedly in
real game ports (`games/playing-with-blocks`, `games/pdxlander`,
`games/puzzleland`, `games/worm`), or just visually inconsistent panel
styling depending on whatever the game was doing at the moment Start was
pressed. Fixed by saving `g_pd_current_font`, forcing `&g_pd_bios_font`
for the whole `pd_impl_sysMenu_draw()` call (both the row-height
calculation via `getFontHeight` and the actual `drawText` calls), then
restoring the game's own font afterward - the overlay now always looks
the same regardless of what the game underneath it is doing with fonts,
and the game's own font state next frame is completely unaffected.
Verified visually against `games/sokoban` (a real system-menu user):
"Restart Level" / "Info" / "Resume Game" render cleanly in the BIOS font.
General shim fix - benefits every game with a registered system menu, not
just the one used to verify it (`games/blockdude`, the other confirmed
system-menu user, also recompiles clean).

### Real, general shim bug found and fixed: `addOptionsMenuItem` borrowed a caller's array instead of copying it (session 11, follow-up)

Direct user report, screenshot evidence: `games/blockdude`'s system-menu
"Music:"/"Colors:" rows showed no option value text at all (just the bare
label and colon). Root cause: `pd_impl_sys_addOptionsMenuItem`
(`shim/pd_impl_sys_extra.h`) used to just BORROW the caller's
`optionTitles` array pointer, matching real Playdate's own API contract -
but `games/blockdude/src/Menus.c`'s `CreateOtherMenuItems()` declares its
`onOff`/`normalInverted` arrays as ordinary LOCAL variables (completely
idiomatic real Playdate source - this dialect has no `static` keyword to
make a function-local "look" persistent the way some real C source
assumes), so by the time the system-menu overlay was actually drawn (many
frames later, on Start), the borrowed pointer referenced stale stack
memory instead of "On"/"Off"/"Normal"/"Inverted". `games/waternet` has
the identical pattern (`musicOptions`/`skinOptions`/`InvertedOptions`,
also plain locals) and would have hit the same bug.

**Fixed at the shim level, not per-game** (direct user instruction, after
an initial per-game fix attempt was reverted: "make the shim copy the
values... don't change games code") - `PDMenuItem.optionTitles` changed
from a borrowed `int**` to a real, shim-owned fixed-size embedded array
(`int*[32]`, generous headroom above waternet's own 24-entry skin list,
the largest real usage in this catalog). `addOptionsMenuItem` now copies
the POINTER VALUES in at registration time - not a deep string copy, since
string literals ("On"/"Off"/etc) are themselves persistent, program-
lifetime data in this dialect (confirmed project-wide), so copying just
the pointers is enough to outlive the caller's own stack frame. General
fix - every game using `addOptionsMenuItem` is now safe regardless of
whether its own options array happens to be a global or a local, matching
real Playdate's own documented contract without requiring every game's
source to work around a dialect gap real Playdate source was never
written to expect.

Verified visually against `games/blockdude`: the title-screen system menu
now correctly shows "Music: On" / "Colors: Normal" (previously just
"Music:" / "Colors:" with nothing after the colon).

### Letterbox margins now actively kept in sync with the current background color every frame (session 11, follow-up)

Direct user request. Vircon32's physical screen (640x360) is bigger than
Playdate's logical one (400x240) - the difference is letterboxed as 4
margin strips around the centered logical area. Real draws never touch
this region (everything routes through `PD_SCREEN_OFFSET_X/Y`, confined
to the logical area), and `clear()` already wipes the WHOLE physical
screen including the margins (an earlier fix, see this file's own
pdxlander investigation) - but only at the MOMENT `clear()` runs. A game
that calls `setBackgroundColor()` without immediately clearing again
would leave the margins showing the PREVIOUS color until its next
`clear()` call.

**Fixed** with a new `pd_impl_drawLetterboxMargins()` (`shim/pd_impl.h`):
repaints all 4 margin strips every single real frame, run unconditionally
right before `end_frame()`'s vsync wait (same "before the wait, not
after" placement rule this project's framebuffer/pushContext work already
established) - wired into both `pd_impl_runFrame()` (the bare
`pd_impl.h`-only driver, e.g. `examples/demo1`) and `pd_impl_runFrame_all()`
(every other game), outside any `shouldRunFrame()` throttling gate, since
the margins are a physical-screen concern independent of the game's own
update cadence. Deliberately uses the FIXED centering offset
(`(screen_width-LCD_COLUMNS)/2`), not the full `PD_SCREEN_OFFSET_X/Y`
macro, since the margins shouldn't move with a game's own transient
camera-shake-style `setDrawOffset`. **Follow-up (same session)**: initially
tracked the game's own `g_pd_backgroundColor`, but per direct user
instruction ("draw always black for the 4 rects") simplified to always
solid `color_black` regardless of the game's current background - a
simpler, more predictable choice than tracking a value that could itself
change frame to frame. Verified visually against `games/waternet`: the
margins render cleanly, and the full 18-game + 3-example catalog compiles
clean after the change.

### `clear()` scoped back down to the logical Playdate screen only (session 11, follow-up)

Direct user follow-up, right after the letterbox-margin work above: "make
sure clear screen only clears playdate screen area." Both `pd_impl_clear`
(`shim/pd_impl.h`, the solid-color path) and `pd_impl_ctx_clear`'s pattern
branch (`shim/pd_impl_context.h`) used to unconditionally wipe the FULL
PHYSICAL 640x360 screen, letterbox margins included - a deliberate fix
from the earlier pdxlander investigation, back when nothing else ever
kept the margins clean between `clear()` calls. Now that
`pd_impl_drawLetterboxMargins()` (just above) independently repaints the
margins black every single real frame regardless of what `clear()` does,
that original reasoning no longer applies - `clear()` also wiping the
margins is now just redundant work, and doesn't match real Playdate's own
narrower concept of "the screen" (400x240 - the letterbox margins are a
Vircon32-only concept real Playdate source was never written with in
mind).

**Fixed**: `pd_impl_clear` switched from the opaque `clear_screen()` GPU
command (which can't be bounded to a sub-rectangle at all) to a bounded
`draw_filled_rectangle()` covering exactly `LCD_COLUMNS x LCD_ROWS`;
`pd_impl_ctx_clear`'s pattern-color row-coalescing loop narrowed its own
iteration range and draw bounds the same way. Both use the FIXED
centering offset (`(screen_width-LCD_COLUMNS)/2`), not the game's own
transient `setDrawOffset` shift - "clear the screen" targets the
conceptual Playdate display consistently, same reasoning as the
letterbox-margin function itself. `clear()` still unconditionally ignores
clip rect/stencil state exactly as the original pdxlander-era fix
established - only the OUTER bound changed, not that part.

Verified visually with `examples/demo3` (a white-background scene, chosen
specifically because it makes the boundary visible unlike waternet's own
black-on-black case): `clear(kColorWhite)` now whites out only the
400x240 logical area, with a crisp, correct black border from the
independent letterbox-margin repaint all the way around it - no bleed
either direction. Full 18-game + 3-example catalog recompiles clean.

### Nineteenth real game ported and running: Death Star Shooter (session 12)

`games/deathstarshooter/` — a port of the real, previously-unmodified
[Death Star Shooter](https://github.com/Darkusagi99/deathStarShooter)
source (`daethstarshooter` per its own `pdxinfo`, by Clement Brandenbourger
/ Darkusagi99) - a crank-controlled defense shooter: rotate a turret
around a fixed, centered Death Star via the crank, fire at enemy
starships spawning from the four screen edges before a 60-second round
timer runs out, with a live score. ~620 lines across 8 files - one of the
smallest, simplest ports in this catalog (similar scope to
`games/bunnymark`/`games/formula1`). No native (non-Playdate) Vircon32
sibling port of this game exists anywhere in this environment (checked
first, per this project's own established practice) - original
asset-layout work, not a reuse of prior art.

**Built clean on the first real compile, assemble, and pack attempt** - no
compile-error iteration needed, and **no shim bugs were found or needed
fixing** during this port - the cleanest port in this catalog by that
measure, matching its small real source size. **Verified working
end-to-end**, including a full ~66-second real round through to Game Over
and a confirmed restart back into a fresh round (not just an early smoke
test) - see `games/deathstarshooter/README.md` for the complete write-up
and screenshot-by-screenshot description.

**Scope decisions confirmed rather than assumed**: `card/card.png`
(launcher-metadata-only per `pdxinfo`'s `imagePath=card/`) is skipped,
confirmed by grep that `src/` never references `"card"` anywhere, not just
assumed from the directory name. This game has genuinely no sound assets
and makes zero `pd->sound` calls anywhere (confirmed by grep) - a real
fact about the upstream source, not a gap. `STATUS_CRANK_DOCKED` was
checked explicitly against the shim source rather than assumed safe:
`pd_impl_sys_isCrankDocked()` always returns `0`/false (no physical crank
on this platform to ever dock), so `update()`'s own (kept, unmodified)
`if(isCrankDocked(pd)) gamestate = STATUS_CRANK_DOCKED;` check simply
never fires - the opposite of a stuck state, since `STATUS_CRANK_DOCKED`/
`drawCrankOutScreen()` stay fully wired and reachable in principle, they
just become permanently unreachable, leaving nothing trapped. Worth
flagging for whoever reads it next: `pd_impl_sys_extra.h`'s own top-of-file
doc comment is now STALE on this exact point - it still says "isCrankDocked
always returns true", while the function itself (and its own adjacent
inline comment) say the opposite - not fixed as part of this port (a
one-line doc comment unrelated to this game specifically), but worth
correcting in a future pass since it directly contradicts the code right
below it.

**One real, previously-undiscovered stale-doc-comment gap found, not a
functional bug**: see the `STATUS_CRANK_DOCKED` paragraph above -
`pd_impl_sys_extra.h`'s header comment claiming `isCrankDocked()` "always
returns true" has been factually wrong since the crank was first
genuinely simulated (an earlier session's own inline comment right next
to the function already says why: "no longer the truthful default"), and
nothing in any prior port's own verification happened to read that stale
line closely enough to catch the mismatch until this port's own
crank-docked scope check did.

**Two real font-asset findings, both already-established technique classes
applied to freshly-checked-first evidence, not new shim work**: both
bundled fonts (`Asheville-Sans-14-Bold`, `Nontendo-Bold-2x`) are baked
black-ink-on-transparent in their real, unmodified source PNGs (confirmed
by direct pixel sampling), but every text draw in this game requests white
text over a black background - the same "registered custom font always
draws its own baked ink color regardless of draw mode" limitation hit
repeatedly across this project (`games/worm`/`games/playing-with-blocks`/
`games/pdxlander`/`games/puzzleland`/`games/retrotime`). Fixed the same way
`games/worm`/`games/retrotime` already established (recolor the glyph ink
to white at bake time, alpha preserved) rather than the white-background-
box alternative (`games/puzzleland`), since EVERY use of both fonts here
wants white text with no mixed case to justify the box approach.
Separately, `Asheville-Sans-14-Bold` was already contiguous real ASCII
order (no reordering needed, matching `games/bunnymark`'s own
`Asheville-Sans-14-Light`), while `Nontendo-Bold-2x`'s own `.fnt` file
lists glyphs in a custom non-alphabetical order (the same class of problem
`games/puzzleland`'s "Mini Sans" fonts hit) - `tools/reorder_font.py`
(unmodified copy) rebuilt a genuine ASCII-ordered table from it, with 18
of 95 printable ASCII codepoints legitimately missing from this font's own
real glyph set left blank (harmless - this game only ever draws digits
through it, for the pre-launch countdown number).

**One real dialect-safety naming rename, not a bug found by the
compiler**: `struct gameInfo` renamed to `GameInfo` in the port
(`game.h`) - upstream reuses the identifier `gameInfo` as BOTH the struct
TAG and, pervasively, the parameter/variable name in every other file
(`struct gameInfo* gameInfo`), legal in real C via separate tag/ordinary
namespaces but risky on this dialect's "a struct's tag name IS its type
name, usable bare with no `struct` keyword" rule (confirmed as a
definition-only keyword by `games/pdxlander`'s own earlier finding) -
renamed the TYPE only, proactively, before attempting to compile with the
collision intact, rather than finding out empirically whether it would
have been fine. Every other struct tag in this small game (`shoot`,
`starship`) had no such collision and needed no rename.

**A real, previously-known asset quirk, documented rather than "fixed" by
altering the asset**: `images/useTheCrank.png` is genuinely 420x240 in the
real, unmodified source (20px wider than Playdate's own 400px screen) -
baked and registered at its real, full size. This never actually renders
in this port's own verification (the crank-docked hint screen is
permanently unreachable on this shim, see above), so it has zero practical
effect here, but is called out explicitly rather than silently cropping a
real upstream asset to "fix" a mismatch that was never exercised.

Also newly confirmed via a fresh repro, not previously documented by name
in this project: `sprintf` doesn't exist on this platform AT ALL (not even
a fixed-arity numeric-formatting substitute) - `"Time : %02d"`/
`"Score : %05d"`/`"Score : %07d"` needed a small new zero-padding helper
(`dss_appendPaddedInt`, built on `itoa`+`strcat`) rather than reaching for
an existing formatString-style function, since none covers zero-padded
numeric output on this dialect.

### Twentieth real game ported and running: Witches (session 13) - a custom Aseprite JSON sprite-atlas bridge, and a real `NULL == -1` memset bug that hard-halted the CPU

`games/witches/` — a port of the real, previously-unmodified
[witches-playdate](https://github.com/CoBinee/witches-playdate) source by
CoBinee ("The battle between light and darkness by two witches", ~7,200
lines across 22 `.c`/`.h` pairs). No native (non-Playdate) Vircon32
sibling port of this game exists - the whole design below is original to
this port. The most architecturally novel port in this catalog since the
original breadth-first shim build: this game does not use Playdate's own
grid-based image tables at all, it ships its own hand-rolled
`Aseprite.c`/`.h` library whose real upstream implementation parses
Aseprite-tool JSON exports (arbitrary packed/trimmed animation frames
within a shared atlas, NOT a uniform grid) via `playdate->file->open()` +
`playdate->json->decode()` **at runtime** - a genuine filesystem+JSON
dependency this shim has never had to bridge before (CLAUDE.md point 3).
**Verified working end-to-end**: the animated title/logo screen with
falling crystals, the crank-spin-to-start `Starter` mechanic, the "LIGHT
UP THE DARKNESS" announce banner, and real interactive battle gameplay
(witch character, AI rival, falling crystals, magic-bolt firing, the
light/dark score bar and countdown timer all live-updating) - confirmed
via a direct pixel diff between two consecutive gameplay frames showing
genuine motion, not a stuck/static screen. See `games/witches/README.md`
for the complete write-up; short version below.

**The Aseprite bridge design, and why it needed no new image-repacking
tooling at all** - the key insight: Aseprite's own JSON export already
describes each animation frame as an arbitrary packed rectangle within one
shared atlas PNG, and this shim's existing `pd_impl_gfx_registerBitmap()`
**already supports registering an arbitrary rectangle within a texture**,
not just a uniform grid (unlike every other sprite-strip port in this
catalog, which needed `registerBitmapTable`'s grid-shape model or a real
repacking tool). `tools/gen_sprites.py` (new) parses every real,
unmodified `.json` export once at build time into `src/sprite_data.h` - a
plain C table of frame metadata (`spriteSourceSize`/`sourceSize`/
`duration`) and named tags (`from`/`to` ranges) - plus
`Aspr_RegisterAllFrames()`, 121 `pd_impl_gfx_registerBitmap()` calls (one
per frame across 11 sprite atlases) giving each frame's exact packed rect
against its UNMODIFIED source PNG, baked as one `<texture>` each. The
rewritten `AsepriteLoadSprite()` then does exactly what every other port's
runtime bitmap loading already does - a static-table lookup by name, then
a real `playdate->graphics->loadBitmap()` call per frame (a registry
lookup on this shim, not a disk read) - no JSON parsing or file I/O
anywhere at runtime. Every frame's exact trimmed rect, draw offset, pivot
math, and per-frame duration is preserved exactly as Aseprite exported it;
animation timing is untouched from upstream, still driven by real
wall-clock milliseconds. Also discovered along the way: only 2 of this
game's 9 bundled fonts are ever actually selected for drawing (`font-0`/
`font-game` - confirmed by grep) - `misaki_gothic` (a ~3700px-tall
Japanese glyph table, way over the 1024px max texture dimension) is loaded
but never drawn, so it's left unregistered (falls back to the BIOS font,
also never drawn) rather than building new cropping tooling for a font
with zero visual effect; `font-1` through `font-5` aren't even loaded by
this game's own source at all.

**A real, previously-undocumented-in-this-exact-form bug, found and fixed
via WebEmulator-only investigation (no native emulator this session, per
direct user preference) after the first built ROM hard-halted the CPU
almost immediately** - confirmed via the F6 CPU/GPU perf overlay reading a
flat 0%/0% (vs. a 2%/13% known-good baseline from `games/bunnymark` on the
identical harness) and frame-by-frame screenshots showing the BIOS splash
animating normally through ~2.5s then freezing solid the instant cartridge
code would take over. Root-caused with on-screen `fillRect` debug markers
bisecting through `eventHandler`'s init sequence and the first
`updateCallback` frame, down to `SceneUpdateBegin()` calling through
`sceneController->update` on the very first frame - which should have been
`NULL` (this whole codebase's Scene/Actor system depends on a deliberate
one-frame-deferred transition pattern) but wasn't. **Root cause**: this
dialect's `NULL` is `-1`, not `0` (VIRCON32_C_DIALECT.md §12, already
known) - but this port's whole `Scene`/`Actor` architecture (faithfully
translated from upstream's own real design) relies on `memset(X, 0,
sizeof(X))` to zero-initialize controller structs, then checks pointer
fields `== NULL`/`!= NULL` to mean "is this slot empty". A
`memset`-zeroed field reads as literal `0`, never becomes this dialect's
actual `-1` NULL sentinel, so every such check was comparing `0 != -1` -
always true - and calling through address `0` (a valid-looking,
non-faulting address on this platform) executes whatever code happens to
be sitting there: an immediate, essentially-random hard crash. This is a
different specific manifestation of the already-documented "don't rely on
this dialect's global zero-init" lesson (`games/pdxlander`/
`games/spaceshipment`'s own entries) - not about whether a global starts
zeroed (it reliably does), but that a genuinely-zeroed field still isn't
NULL here. **Fix, scoped to exactly the affected fields** (traced by
checking which fields are ever READ while still holding their
post-`memset` value, vs. fields always reassigned before being read - the
latter needed no fix): `Scene.c`'s `SceneController`
(`update`/`unload`/`transition`/`userdata`, explicit `= NULL` right after
the memset) and `Actor.c`'s `ActorController`
(`prioritys[]`/`orders[]`/`tags[]` - the empty-list sentinels every
`Actor*` linked list depends on - plus the free-list's own last-node
terminator, never set by the existing init loop since it only walks
`kActorEntry - 1` links). Verified fixed via the same F6 overlay (CPU/GPU
load became real and nonzero, never stuck flat at 0%) and full visual
gameplay verification end to end.

**A second, separate, only-partially-fixed performance characteristic**,
found investigating a user report that CPU stayed pegged high during real
gameplay even after the halt was fixed: profiled flat at 42-100% CPU over
a sustained 40-second gameplay window (no ramp-up - a flat elevated cost,
not a leak). Root cause: `Back.c`'s 50×25=1,250-cell board issues one real
GPU `drawBitmap` call per cell, every single frame (this game clears the
whole screen every frame, so there's no "skip redrawing unchanged content"
trick available). A genuine, safe, zero-visual-difference partial fix was
found and applied: direct pixel inspection found exactly 2 of the 9
darkness-level tiles (fully-light and fully-dark) are solid single-color,
the other 7 are genuinely dithered - `BackDraw()` now batches contiguous
runs of the 2 solid levels into one `fillRect` call per run (pixel-identical
to the original, since a solid color batched is identical to drawing it N
times), leaving the 7 dithered levels drawing exactly as before with zero
visual change. Honestly documented as NOT fully resolving the high-CPU
characteristic (still 82-100% after the fix). **Follow-up, directly
root-caused** via two temporary on-screen debug counters (alive
`Magic`-actor count, count of `Back` cells at a non-extreme/dithered
level): NOT a leak - alive magic-bolt count stayed a small bounded number
throughout a 2-minute continuous-fire session. What genuinely grows,
confirmed directly in captured screenshots: the `Back` board's own "light"
column the player actively carves through the darkness - real upstream
`YouFire()` fires a fresh bolt **every single frame** the witch faces
toward the current aim direction (no cooldown/button-gate - a faithfully
ported design choice, not a bug), so sustained firing in roughly one
direction repeatedly clears the same column, visibly growing taller the
longer that continues. Real, bounded (board is a fixed 25 rows), but
genuinely scaling: more cleared rows means more `fillRect` batch calls per
frame, since the existing row-based batching still costs one call per ROW
of a tall cleared column rather than one call for the whole column - a
real, identified, NOT-yet-implemented further optimization (merge
identical same-color runs across consecutive rows into one taller
`fillRect`, a bounded 2D extension of the row-batching already shipped).
Deliberately not implemented this session (added correctness risk of a
full rectangle-merge algorithm vs. diminishing-but-real returns once other
draw sources - magic bolts/crystals/cat/rival/notice/status - also
contribute their own real per-frame cost) - a concrete, well-understood,
scoped next step for anyone continuing this port, not swept under the rug.

**New dialect findings**: `extern` on a function PROTOTYPE fails to
compile ("expected ';'") - the dialect's `extern` support is for
**variables** only (`ParseExternVariableList`); every other port's own
headers already omit `extern` on function prototypes by convention, so
this had never been hit by name before - this game's real upstream header
style (`extern void Foo(void);` on every prototype) surfaced it fresh,
fixed project-wide across this port's headers with one `sed` pass, minimal
repro kept as `probes/p32_witches_extern_funcdecl`. `static` (functions
AND file-scope variables) doesn't compile at all - already in the
dialect's own cheatsheet, but this is the first port to write substantial
fresh `static`-heavy code (matching upstream's own idiomatic C style)
rather than inherit already-`static`-free source - fixed by dropping it
project-wide (this dialect has no true internal-linkage concept anyway,
single TU). Confirmed via a dedicated probe
(`probes/p31_witches_fnptr_voidstar`) before committing to this game's
whole callback architecture: a function whose real signature takes a
specific struct pointer (not `void*`) CAN be cast to a generic
`void(void*)`-shaped function pointer type and called through it with an
unrelated pointer argument - but only with an **explicit cast at the
assignment site** (`(ActorFunction*)&SomeFunc`, not a bare
`&SomeFunc` - which is rejected outright, "types are not compatible").
Also re-confirmed in a new file: `'\0'` silently parses as the character
`'0'`, not a null terminator (already documented elsewhere in this
project, hit again in `Aseprite.c`'s own sprite-slot empty checks); and
`struct X` at a USE site fails even in freshly-written code with no excuse
for not already knowing the rule - an oversight where `Aseprite.h`/`.c`
initially kept the `struct` prefix pervasively (every other file in this
port correctly dropped it from the start), caught by the compiler and
fixed with a scripted regex pass that carefully left the actual `struct
X { ... }` definition sites untouched.

**General shim change**: `PD_MAX_BITMAP_ASSETS` raised from 64 to 256
(`shim/pd_impl_bitmap.h`) - this game's own Aseprite-frame registration
alone needs 121 individually-registered bitmap regions, already well past
the previous cap; bumped with real headroom, matching this project's own
established convention for this class of fixed-capacity registry.

### Twentieth real game ported and running: You Cannot Go Back (session 12)

`games/youcannotgoback/` — a port of the real, previously-unmodified
[You Cannot Go Back](https://github.com/) source by Tim Martin
(`Playdate_Api_SDL2/src/srcgame_YouCannotGoBack/`, ~6,000 lines) - a
memory/puzzle dungeon crawl: navigate ~35 procedurally-generated rooms
across 3 levels, remembering hints (spells/numbers/symbols/shield colours/
Greek letters) given in one room to answer a puzzle in a later one, reach
the treasure without running out of lives. By far the largest, most
room-type-diverse port in this catalog to date - 20 distinct playable room
types (start/stairs/chest/empty/gamble/pword/bridge/stones/boxes/greek/
maze/maths/shapes/pattern/arrows/dark/saw/bomb/spikes/spikeball, plus
shortcut/death/final/end), each its own module, dispatched through one
shared state machine (`game.c`'s `dungeonUpdateProc`/`gameLoop`).

**Verified end-to-end via real driven gameplay, not a static screenshot**:
built clean on the first full compile pass after all dialect fixes landed
(no shim changes needed at all this session - see below for why), packed,
and driven through real interactive play via Puppeteer-scripted button
input against a private, checksum-verified WebEmulator serving directory -
the Start room (logo, border decoration, "Best Played In Portrait Mode!"
callout with a genuinely-legible fix, see below), a Gamble room's spinning
prize wheel (real physics: angle visibly decelerating frame to frame) and
its real outcome message box ("YOU FEEL BAD"), a Maze room's dashed
intermittent-visibility path lines, two further distinct room layouts, and
a full death-to-restart cycle correctly regenerating a fresh dungeon and
landing back at a new Start room - see `games/youcannotgoback/README.md`
for the complete write-up and screenshot descriptions. Per the task's own
explicit scope instruction, not all 20 room types were individually
screenshotted this session - every one compiles and is wired into both
dispatch switches, only the ones actually visited during the driven
playtest were visually confirmed on screen; the README lists exactly which
those were and flags the rest for a future spot-check.

**A genuinely new dialect finding, not previously hit by any prior
port**: **`#pragma once` is not a supported preprocessor directive on
this dialect** (`fatal error: unsupported preprocessor directive
"pragma"`) - `VIRCON32_C_DIALECT.md`'s own directive table already listed
only `#include`/`#define`/`#undef`/`#ifdef`/`#ifndef`/`#else`/`#endif`/
`#error`/`#warning` as supported, but no prior port's own header set
happened to actually use `#pragma once` (small header counts, or manual
guards already used incidentally) until this port's 31 headers hit it for
real. Fixed with a one-shot Python pass converting every header to manual
`#ifndef X_INCLUDED`/`#define X_INCLUDED`/`#endif` guards.

**A second new finding: this dialect requires every identifier (including
file-scope globals) to be declared/defined textually BEFORE its first
use, with no hoisting at all** - a genuinely single-pass compilation
model. Hit repeatedly: a global used by a function defined ABOVE the
global's own line failed with `identifier "..." has not been declared`,
even though both are plain file-scope declarations in the same
translation unit. Fixed by moving each such global above its first use,
or adding an explicit forward declaration where reordering the whole file
wasn't practical (`game.c`'s `gameWindowLoad` calls a spell-name-table
initializer defined much later in the same file). Worth checking
specifically in any future large port whose upstream source interleaves
functions and globals in an order a real (hoisting) C compiler tolerates
but this one won't.

**A third finding, confirmed by direct test rather than assumed from the
shim's own precedent**: **`typedef struct { ... } Name;` (anonymous
struct body + typedef) does not compile** (`error: expected a type`).
This project's own shim headers never actually exercised this exact form
either - `pd_api_core.h`'s `PDRect` is a NAMED `struct PDRect { ... };`
with no typedef, tag used bare afterward - this port's own upstream
`typedef struct { ... } Dungeon_t;`/`Player_t`/`Clutter_t`/
`RoomDescriptor_t` all needed converting to the named-struct-no-typedef
form to compile at all.

**A fourth finding: a GAME-DEFINED helper function taking a real Playdate
struct BY VALUE is exactly as illegal as a real `pd_api.h` function
would be** - this project's own by-value-struct rule
(VIRCON32_C_DIALECT.md §15.1) had so far only ever been applied to the
real `pd_api.h` surface itself (fixed inside the SHIM). This game defines
its own convenience wrappers (`renderText`/`renderTextInFrame`/
`renderFrame`/`renderHintNumber`/`renderBorderText`) taking a `PDRect` by
value as their own game-level API choice - a real compile error
(`functions cannot pass arguments of size > 1`) needing the identical
out-pointer conversion at the GAME level. Each converted function
immediately copies `PDRect _b = *_bPtr;` into a real local so its own
internal field mutations (used for text-centering math) don't leak back
into the CALLER's original struct - several real call sites depend on
exactly that isolation (a caller reusing its own `PDRect` variable for a
second, unrelated draw immediately after the first call).

**Two documented, deliberate game-level simplifications forced by
already-known shim limitations (not new shim bugs)**: (1)
`levels/spikes.c`'s spike-reveal animation used real Playdate's
`setBitmapMask` on a ROM-texture sprite - a documented no-op on this shim
(masking only ever samples a REAL pixel-buffer bitmap's bits). Direct
pixel inspection of the real source assets confirmed the mask is exactly
redundant with the sprite's own alpha shape (a pure vertical cutoff, not a
real silhouette mask) - reimplemented with a real `drawScaledBitmap`
vertical-squash reveal anchored at the same fixed baseline instead, no
mask table baked at all. (2) `levels/shapes.c`'s "Shapes" room pre-bakes a
45-degree-rotated look via `pushContext`+`drawRotatedBitmap` of ANOTHER
offscreen bitmap - impossible on this shim (`drawRotatedBitmap`/
`drawBitmap`/`drawScaledBitmap` are all a documented no-op while pushed,
and `drawRotatedBitmap` additionally only ever works on a ROM-texture
source regardless). Investigating the room's own LOGIC first (not just
its rendering) found it has no actual correctness check on the player's
answer at all (`tickShapes` never compares the player's choice against
the "correct" shape) - a decorative memory room, not a real pass/fail
puzzle, making an exact diamond-tilt cosmetic difference low-stakes to
simplify. Redrawn using the REAL `pd->graphics->rotatedBitmap()` API call
(returns a new rotated bitmap from a pixel-buffer source, works fine
outside a pushed context) plus a flip applied at plain `drawBitmap()` draw
time.

**A real, general-shim-adjacent technique, not a bug**: this level's
`levels/greek.c` builds puzzle text from real UTF-8 Greek Unicode string
literals in upstream source - a real, untested risk on this dialect's
documented CP1252/Latin-1 source charset (`VIRCON32_C_DIALECT.md` section
12). Since every such string is purely internal (built at runtime, shown
only through one registered font, never compared against real UTF-8
anywhere else), this port maps the 45 real Greek glyphs actually used
onto a private ASCII placeholder codepoint range (40..84, deliberately
avoiding backslash/double-quote) via a new one-off tool
(`tools/gen_greek_font.py`) that crops each real glyph from its real
source position into a new ASCII-ordered atlas - the baked texture still
shows the real correct Greek letter shapes, only the codepoint used to
select a glyph changed. First time this project has needed to route
around the CP1252-source-charset constraint for a real gameplay feature
(prior ports' text has always been plain ASCII upstream).

**One real bug found and fixed in this game's own source** (not
upstream's fault - a straightforward by-value-struct violation, not a
design flaw): `sprite.c`'s `getSprite()` upstream returns a `struct
CBitmap` BY VALUE - a 38-word struct (36 region pointers + width/height).
Converted to the standard out-pointer idiom (`void getSprite(..., CBitmap*
out)`), all ~85 call sites in `initSprite()` rewritten to pass `&dest`
instead of assigning a return value - the single largest mechanical
rewrite in this port.

**No shim changes were needed this session** - a first for a port this
large in this project's catalog. Every architectural obstacle
(`setBitmapMask` on ROM textures, `pushContext`'s drawBitmap/
drawRotatedBitmap no-op scope, the CP1252 source-charset constraint) was
already a documented, known shim boundary from prior sessions; this port
worked around each at the game level rather than needing a new shim
capability.

**Known, honestly-documented open items** (see the README's own closing
section for the full list): portrait/rotated mode is reachable via the
system menu (only when a player manually overrides "Auto"/"Landscape" -
the default `m_autoRotation` path can never trigger it, since this shim's
`getAccelerometer()` always reports `(0,0,0)`) but shows an incomplete
scene, since the bulk of this game's own visuals route through
`drawBitmap`/`drawText` while pushed - a real, pre-existing, already-
documented gap, not new to this port; not all 20 room types were
individually screenshotted this session (a deliberate scope choice per
the task's own instruction, every type compiles and is dispatch-wired
regardless); and the Greek room type's own on-screen text specifically
wasn't one of the rooms this session's driven playtest happened to reach,
so the placeholder-codepoint font atlas is confirmed to load and compile
correctly but not directly visually confirmed on screen this session.

### Real bug found and fixed immediately after You Cannot Go Back's first completion pass: an uninitialized global crashed the Shapes room, two different fault signatures from one root cause (session 12, follow-up)

User-reported crash, real native-emulator screenshot: `ERROR: INVALID
MEMORY READ`, IP = `0x10000B1C` - inside BIOS ROM range (`0x10000000+`),
not this cartridge's own `0x20000000+` range, so this project's own
`-g program`/`-g v32` debug symbols couldn't map it directly. Per this
file's own waternet "unbounded per-frame heap leak in getTableBitmap()"
precedent, a BIOS-range IP does not mean "unfixable" - it usually means
the SAME cartridge-side corruption happened to fault while control was
inside a BIOS routine that specific time. A second reproduction confirmed
exactly that: `ERROR: INVALID MEMORY WRITE`, IP = `0x20001B11`, squarely
inside the cartridge's own range this time and directly mappable.

**Root cause**: `games/youcannotgoback/src/levels/shapes.c`'s
`g_ycgb_shapes_shapes[3]` (an `LCDBitmap*[3]` global) had no explicit
initializer, and `tickShapes`'s `_doInit` block used the real,
unmodified upstream source's own real-C "only build this once"
optimization verbatim: `if (g_ycgb_shapes_shapes[i] == NULL) { ... =
newBitmap(...); }`. Two compounding, already-independently-documented
facts about this dialect make that check never actually true: globals
are not reliably zero-initialized here at all (the exact bug class that
crashed the Witches port, and flagged as a real risk by the coordinator's
own original task brief for this port's ~20 level-type modules), AND
even a genuinely-zeroed value still would not equal `NULL`, since `NULL`
is `-1` on this dialect, not `0` (VIRCON32_C_DIALECT.md section 12). So
`newBitmap()` was essentially NEVER called - `g_ycgb_shapes_shapes[i]`
stayed raw garbage for the whole game, and that garbage `LCDBitmap*` fed
into two separate places every time the Shapes room was drawn: (1)
`pushContext()`/`drawBitmapAbs()` used it directly - plausibly the BIOS-
range fault's source, if a garbage `textureID`/`regionID` field ever
reached a real BIOS `select_texture`/`select_region` call; (2)
`pd->graphics->rotatedBitmap(g_ycgb_shapes_shapes[g_ycgb_shapes_win],
...)` reads `bitmap->width`/`bitmap->height` from the SAME garbage
pointer to compute a rotated bounding-box size, then internally calls
`pd_impl_gfx_newBitmap()`, which computes `size = rowWords * height` from
those garbage dimensions and calls `memset(bmp->pixels, fillWord, size)`
- a wildly corrupted destination/count. **Confirmed by debug-symbol
mapping, not just theorized**: `compile -g` + `assemble -g program`
against the exact reported second-crash address range
(`0x20001B0C`-`0x20001B14`) mapped precisely onto `misc.h`'s own
`__function_memset` body (the `sets` string-fill opcode reading
`CR`/`DR`/`SR` off the stack and faulting on the write) - exactly the
mechanism worked out from code reading alone, before the debug symbols
were even checked.

Both crash signatures trace to this ONE bug, manifesting differently
depending on which exact garbage bytes happened to occupy that
uninitialized memory at the time - a second real-world confirmation
(after waternet's own) that a BIOS-range and a cartridge-range fault can
be the identical root cause seen twice.

**Fix**: replaced the broken `== NULL` lazy-init check with a real,
explicitly-initialized boolean flag (`bool g_ycgb_shapes_initialized =
false;` - an EXPLICIT initializer on a global genuinely IS honored
correctly by this compiler, a completely different code path than
relying on implicit zero-init) gating a single unconditional allocation
loop that runs exactly once, the first time the room is entered. A
project-wide grep for the same `== NULL`-gated lazy-init pattern
confirmed no other file in this port has it - this was the only
instance.

**Verified**: a temporary debug patch to `generate.c` (forcing room
index 1 to always be `kShapes`, reverted before the final rebuild) plus a
WebEmulator+Puppeteer repro run confirmed the fixed build renders the
Shapes room's real content correctly (three plain candidate squares, one
rotated/flipped target square, all with real colored quadrant/circle
patterns) with no crash, continuing normally through the room's own
fade-out transition afterward.

**Worth remembering**: this is now the SECOND time in this project a
report with a BIOS-range IP was root-caused successfully by treating it
as "the same cartridge-side bug, just surfaced inside a BIOS call this
time" rather than as unmappable/unfixable - worth continuing to reach
for a second reproduction attempt (or, as here, reasoning through the
likely call chain and confirming it against debug symbols once ANY
mappable address is available) rather than giving up at the first
BIOS-range report. Also worth remembering as the second real instance
(after Witches) of upstream's own idiomatic real-C "lazy static
allocation via a NULL-check" pattern being a genuine, load-bearing crash
risk on this dialect specifically because it silently fails in a way
that looks like it should work (the check itself compiles and runs
without error, it just is never true) - worth proactively grepping any
future port for this exact `if (X == NULL) { X = malloc/alloc-like-call
(); }` shape on a global, not just waiting for a crash report to find it.
