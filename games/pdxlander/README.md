# pdxlander (session 9)

A port of [pdxlander](https://github.com/cofinalsubnets/pdxlander) - gwem's
Playdate port of **XLander** (1992), Paul Riddle and Mike Friedman's
three-dimensional, view-oriented lunar-lander simulation for X11. Single-file
source (~770 lines in the original, ~1200 after this port's dialect
conversion and comments), no image/sound assets at all - purely procedural
wireframe 3D rendering (a hand-rolled perspective-projection pipeline: a
linked-list "line database", world-to-view transform, near-plane clip,
perspective divide, screen-space clip) plus one registered font. Controls:
d-pad for lateral thrusters, A/B or the simulated crank (L/R) for the retro
thruster.

## Status: fully playable, verified end-to-end

Title screen -> unpause -> gravity/thrust physics -> wireframe terrain
render -> landing-pad radar -> crash/land scoring, all confirmed working via
the WebEmulator+Puppeteer workflow. See the bug write-ups below for the two
real, non-trivial defects found and fixed along the way (one shim-level
dialect discovery, one game-level uninitialized-global crash) and the
performance investigation that followed.

## Assets

Same font as `games/bullethell` - Roobert-10-Bold, the real Playdate system
font this game's own source requests by path
(`/System/Fonts/Roobert-10-Bold`), sourced from
`C:\github\Playdate_Api_SDL2\Source_pdxlander\System\Fonts` (per-glyph
widths extracted from Panic's own `.fnt` metrics file via
`games/bullethell/tools/fnt_to_widths.py`, reused as-is - confirmed
byte-identical output, same font). `pd_impl_gfx_registerFont()` registers it
under the exact path string the game's own `fontpath` global already uses,
so no game-code edit was needed for the font call site at all.

## Dialect conversion notes

Beyond the by-now-standard list (no ternary, no comma operator including a
`for` loop's increment clause, no `static`, no unnamed prototype parameters,
no `f`/`u` literal suffixes, `Type[N] name` array order, no
`<angle-bracket>` includes, mandatory `&function` for callbacks, `const
char*` -> `int*`, `sinf`/`cosf`/`atan2f` -> `sin`/`cos`/`atan2`) - see
`src/pdxlander.c`'s own top-of-file comment for the full itemized list, and
the shim/dialect findings below for what's genuinely new.

- **`typedef struct { ... } Name;` (typedef'd anonymous structs)** -> plain
  `struct Name { ... };`, referenced as `struct Name` at every DEFINITION
  site. `LANDER`'s dead `char controls[7];` field (declared, never read or
  written anywhere in the original) was dropped outright.
- **4x4 perspective matrices were `float[4][4]` function PARAMETERS** -
  flattened to `float*` (16 elements, row-major, `M[r][c]` -> `M[r*4+c]`)
  throughout `LoadPerspectiveMatrix`/`MultPerspective`/`WorldToDisplay`,
  sidestepping multi-dimensional array parameter decay (never proven
  elsewhere in this project).
- **`formatString` is gone from this shim's ABI entirely** (not just
  reduced to single-string like `error`/`logToConsole` - `pd_api_sys.h`'s
  own header comment confirms this was a deliberate, permanent removal).
  Every dynamic-message call site (crash/landing score messages, the
  gravity/velocity HUD readouts) now builds its string manually via
  `itoa`/`strcat` and a new `format_float()` helper - real `%d` has an
  exact `itoa` equivalent; real `%.2f`/`%06.2f` do not (`string.h`'s own
  `ftoa` is a fixed-5-decimal formatter with no precision/width control),
  so `format_float(value, minIntDigits, buf)` reimplements round-to-nearest-
  hundredth and zero-padding directly.
- **Real, non-trivial performance-testing detail**: `sizeof` macros like
  `#define THRUSTSIZE (sizeof thrust_data / sizeof (Line3D))` need BOTH
  operands parenthesized in this dialect - `sizeof thrust_data` (bare
  identifier, valid standard C, no parens needed) produced `expected '('`
  once macro-expanded into a real call site; adding parens around the
  array name too (`sizeof(thrust_data)`) fixed it.
- **`return`ing a `const`-qualified local from a non-const-returning
  function is rejected** (`"cannot assign const int to int: discards const
  qualifier"`) - real C allows this freely for a plain scalar value copy;
  `Clip()`'s `const int crash = 2;` became a plain `int`.

## Real dialect discovery: `struct` is a DEFINITION-only keyword here

The single most time-consuming finding of this port, and worth documenting
prominently since it will bite any future port of K&R-style C that defines
**and reuses** its own `struct Name { ... }` types repeatedly (every other
port in this project so far has only ever used pd_api's OWN pre-defined
struct types, or plain global instances declared once - never hit this):

**Writing `struct Name` at a USE site (not the definition) is a hard parse
error in this dialect** - confirmed via several minimal isolated repros
before touching this port's real code again:

```c
struct Node { int val; struct Node* next; };   // FAILS at ITS OWN member -
                                                // "expected a type"
struct Node n;                                  // ALSO fails - "expected '{'"
```

Both fixed the same way: drop the `struct` keyword at the use site, keep it
only where the type is first defined - `Node* next;`, `Node n;`. This
dialect auto-registers a struct's tag as a directly-usable bare type name
the moment it's defined, unlike standard C (which requires either the
`struct` prefix or an explicit `typedef` at every use). The clue that
cracked it: `pd_api_core.h`'s own `LCDRect_make(..., LCDRect* out)` already
uses the bare form with no `struct` keyword and no typedef anywhere - a
detail every earlier port happened to never need to notice.

This is what made the initial "expected a type"/"expected '{'" errors look
like two DIFFERENT, unrelated bugs (self-referential struct members,
by-value struct-in-struct nesting) before the real, single, simple rule was
found - `struct dbentry`'s `Line3D line;` member was flattened into six
plain floats (`x1..z2` directly on `dbentry`) as a side effect of chasing
the wrong theory first, but works fine either way and was left as-is rather
than reverted just to prove the point twice.

## Real bug found and fixed: black-on-black title/HUD labels

Real Playdate draws this game's labels (score/gravity/velocity readouts,
the pause/crash messages) with a BLACK background rect and WHITE text,
achieved via `pd->graphics->setDrawMode(kDrawModeFillWhite)` (set once,
globally, at startup) - real fill modes work as a true per-pixel alpha
mask (paint "ink" pixels the fill color, leave "background" pixels
untouched/transparent so the rect shows through), which a GPU multiply-
color tint on an already-flattened black-ink-on-white-background PNG
texture region can't reproduce (the same "no per-pixel invert on a ROM
texture" wall already documented for `setInverted` elsewhere in this
project). Confirmed empirically (not guessed): with the label rect left
black, `drawText` genuinely draws - the label just disappeared because it
was black ink on a black rect, not because nothing was being drawn. Fixed
by drawing labels with a WHITE background instead of black - text reads
black-on-white, fully legible, just not the highlighted black box real
hardware shows (matches this port's other already-accepted "normal, not
inverted, polarity" differences from `setInverted`'s own documented no-op).
Also needed: an explicit `clear(kColorWhite)` at startup, since (unlike
real Playdate) this shim's GPU doesn't implicitly start blank/white before
the first draw call - without it, the very first frame (the paused title
screen) rendered on a solid black background.

## Real bug found and fixed: CPU HALTED - uninitialized globals in the world/craft/thrust/shadow line databases

**User report, confirmed on both the WebEmulator and the native
`Vircon32.exe`**: after unpausing, gameplay froze solid (HUD values like
Velocity stuck at the exact pre-thrust value, never advancing, even across
30+ real seconds) and the native emulator's own titlebar eventually showed
`(CPU HALTED)` - a genuine hardware trap, not merely a slow frame.

**Root-caused by bisection** (WebEmulator+Puppeteer iteration, much faster
than native-emulator UI automation - confirmed working but slow to drive
programmatically): disabling `DisplayWorld()` entirely made the game run
correctly (HUD updating every frame) - isolating the fault to the
`DBPlot`/`WorldToDisplay`/`Clip`/`LoadPerspectiveMatrix`/`MultPerspective`
pipeline. Narrowed further by calling `DBPlot()` on progressively smaller/
simpler databases (`world` alone, then `craft` alone - just 16 small,
fixed, hand-authored lines, no random terrain at all) - **still hung**,
ruling out anything data-scale-dependent (random terrain values, world
coordinate magnitude). Making `WorldToDisplay()` return immediately (do
NOTHING) **still hung** - ruling out the whole projection pipeline itself.
That left `DBPlot`'s own linked-list walk (`for (entry = db->lines; entry;
entry = entry->next)`) as the only remaining suspect - confirmed
conclusively by adding a temporary hard iteration cap (`&& loopGuard < 20`):
the game immediately started working correctly with the cap in place,
proving the list walk was the fault, either an actual cycle or an
effectively-endless walk through unrelated memory.

**Real root cause**: `world`/`craft`/`thrust`/`shadow` (the four global
`database` structs) never had their `.lines`/`.linecount`/`.segcount`
fields explicitly set to `NULL`/`0` before their first use - the original
C source relies entirely on real C's guarantee that global structs start
zero-initialized. `DBInsert()` only ever INCREMENTS `linecount` and
PREPENDS onto `lines` (`entry->next = db->lines; db->lines = entry;`) -
it never has a reason to *read* `lines` as anything but "whatever's
already there". If this dialect's own zero-initialization guarantee for
globals doesn't hold (unconfirmed either way - not proven false, just
never proven true, and the evidence here points at it not holding), the
very FIRST inserted entry's `next` field would point at garbage instead of
`NULL`, and walking the list later runs straight past the real entries
into unrelated memory, reading it as further `dbentry` nodes indefinitely
(or until it happens to fault) - exactly matching the observed "CPU
HALTED" and the loop-cap experiment that fixed it immediately.

This exact mechanism also explains why the title screen rendered
correctly first: `DBInsert`/`DBInitFromData` (called once at `kEventInit`,
building all four databases) never WALKS the list, only builds it - the
corruption is silent until the very first `DBPlot()` call, which only
happens after unpausing into real gameplay.

**Fix**: explicit `db->lines = NULL; db->linecount = 0; db->segcount = 0;`
added at the top of `DBInitFromData()` (covers `craft`/`thrust`/`shadow`,
all three built through it) and independently at the top of `LoadWorld()`
(builds `world` directly via its own `DBInsert` calls, never going through
`DBInitFromData`). A related, smaller instance of the same uninitialized-
global class was fixed proactively in the same pass: `lander.pitch/roll/
yaw` are never assigned anywhere in the whole game (a real, deliberate
upstream design - this camera only ever translates, never rotates) but are
used as direct array indices into `SIN[TWOPI100]`/`COS[TWOPI100]` inside
`WorldToDisplay` - a garbage (rather than merely wrong) value there would
be an out-of-bounds array read, not just a visual glitch. Explicitly
zeroed in `InitializeLander()` even though it wasn't, on its own, the
actual cause of the halt (verified by testing it in isolation first - the
hang persisted with only that fix in place, which is what pointed the
investigation at the database-walk mechanism instead).

**Verified**: the full, non-bisected game (all four databases, full random
terrain generation, no artificial caps) runs correctly end-to-end after
the fix - title, unpause, physics, wireframe terrain rendering, landing-
pad radar, and a complete crash cycle (`CRASH!! Final Score:0` message)
all confirmed via screenshot.

## Real shim feature added: LCDPattern support (`(LCDColor) &pattern[0]`)

This game's control-panel backdrop (`panel_bg`, a checkerboard dither) is
drawn via `fillRect(..., (LCDColor) panel_bg)` - real Playdate's own
"cast an `LCDPattern` to `LCDColor`" idiom, which this shim never
implemented at all (`CLAUDE.md`'s own earlier scope notes explicitly said
"no LCDPattern support anywhere in this shim"). Checked the reference
`Playdate_Api_SDL2` project's own font/pattern handling before building
this - no shortcut available, this needed real work.

Two dialect-level findings needed before any of it worked:
- `(LCDColor) panel_bg` (implicit array-decay-then-pointer-to-int cast in
  one step) doesn't compile here (`"cannot convert expression type from
  int[16] to int"`) - spelled `(LCDColor) &panel_bg[0]` instead, an
  explicit address-of that sidesteps the implicit chain.
- `0b10101010`-style binary literals aren't supported at all (`"bad
  floating point literal"`, a real, confirmed compile error) - converted
  to hex (`0xAA`/`0x55`/`0xFF`).

Real implementation added to `shim/pd_impl_context.h` (`pd_impl_ctx_hspan`,
the one low-level span drawer every rect-decomposable primitive already
routes through - fillRect/drawRect/fillTriangle/fillEllipse/setPixel/clear
all get real pattern support for free): exact per-pixel pattern
application for the pushContext software-target path (cheap, already
doing per-pixel work there for stencil), and a bounded, honest
GPU-path approximation for the live screen (one GPU draw call per ROW,
using whichever bit is more common among that row's 8 mask-visible
pixels - real per-pixel replay would cost one GPU call per PIXEL for a
genuinely dithered pattern, the same class of O(width) blowup this
project has already found and fixed once for real, see CLAUDE.md's
drawRect entry).

**Real bug found and fixed while building this** (`probes/p24_pattern`,
kept as a permanent regression probe): the GPU-path row approximation
originally broke exact 50/50 ties with a fixed "favor white" rule - but a
classic alternating dither byte (`0xAA` row / `0x55` row) is EXACTLY tied
on every single row, so the whole fill collapsed to solid white, invisible
against a white background (not just imprecise - completely wrong).
Fixed by breaking ties on the absolute screen row's parity instead, so
tied rows alternate and the fill reads as a genuine striped dither.

## Performance: two real fixes, one reverted architectural mismatch

The user flagged the emulator sitting at its full per-frame CPU budget
during gameplay (visible as a solid-red bar via the WebEmulator's F6 CPU/
GPU overlay, and the native emulator's own "On-time 60/60 (100%)"
readout) even after the crash-fix above. Two real, safe fixes landed; one
plausible-looking approach was tried, found to visibly break rendering,
and reverted - all three are worth recording:

1. **Exact rotation-matrix simplification (kept)**: `lander.pitch/roll/
   yaw` are always `0` in this game (see the uninitialized-global section
   above - confirmed by grep, never assigned anywhere, a deliberate
   upstream design). With `SIN[0]=0`/`COS[0]=1`, `WorldToDisplay`'s full
   9-term rotation-matrix multiply per axis per endpoint algebraically
   collapses to a pure identity transform (`tx=VP[0]`, `ty=VP[1]`,
   `tz=VP[2]`) - worked out by hand, confirmed exact (not an
   approximation), and left as a comment in the source for anyone who
   ever re-adds camera rotation later. Removes real per-line floating-
   point work but wasn't enough alone to bring CPU usage down
   meaningfully by itself.
2. **Distance-based culling in `DBPlot` (tried, reverted)**: skipping the
   expensive `LoadPerspectiveMatrix`/`MultPerspective` pipeline for world
   lines beyond some radius from the camera, wrap-aware (folding the
   delta back into the world's own wraparound range first, so it
   wouldn't incorrectly cull terrain that's actually near via
   wraparound). **User-confirmed visibly wrong** even at a fairly
   generous radius (6000, well under the 10000 half-world-size) -
   investigated and understood why: this renderer's perspective divide
   (`S = fd/(z+fd)`, `fd=200`) has NO natural far-clip behavior - distant
   points don't leave the screen, they converge toward the vanishing
   point near screen-center and stay visible, compressed. A hard distance
   cull removes exactly the compressed-but-legitimately-visible far
   terrain the original algorithm's projection model is designed to keep
   showing - an architectural mismatch with this specific renderer's
   style, not a threshold-tuning problem, so it was reverted rather than
   chasing a "safe" radius that doesn't really exist for this rendering
   approach.
3. **Coarser terrain generation density (kept)**: `EDGE_LENGTH` (the
   terrain grid's cell size) doubled from `1000` to `2000` - since grid
   line count scales roughly with `1/EDGE_LENGTH^2`, this is a real ~4x
   reduction in the world's total line count, uniformly, with no
   rendering-logic changes and no risk of the "holes"/incorrect-looking
   gaps the distance cull produced (the result is still a complete,
   fully-connected wireframe landscape, just chunkier/coarser peaks - a
   legitimate, honest visual tradeoff for a 1992 algorithm that assumed a
   much faster CPU than this fantasy console provides, not a broken
   approximation).

**The real dominant bottleneck, found afterward**: even with all three
fixes above, an EMPTY scene (just the small craft model, no terrain
visible at all) was still pegging the CPU meter - directly disproving
"terrain complexity" as the cause. Root-caused to `shim/pd_impl_context.h`'s
`pd_impl_ctx_fillRect`: it looped ONE GPU draw call PER ROW even for a
plain solid color with no stencil, drawn straight to the screen - a real,
previously unnoticed O(height) blowup on every `fillRect` call in every
game using this shim (the same class of bug already found and fixed once
for `drawRect`'s edges, CLAUDE.md session 8, but missed here because
fillRect's per-row cost "looked justified" - true for a CPU-side pixel
buffer, false for a GPU primitive that can fill a whole 2D box in one
call). This game's own HUD (`panel_bg`'s 400x60 checkerboard, the radar
box, the fuel gauge, six `draw_label` background rects every frame,
regardless of terrain) was silently paying for hundreds of GPU calls a
frame just for background fills. Fixed with a real O(1) fast path: one
`draw_filled_rectangle` call for the whole rectangle whenever there's no
pushContext target, no stencil, and no pattern color (the only cases that
genuinely still need per-row work) - confirmed via the WebEmulator's F6
overlay dropping from solid red to green on a scene with almost nothing
else drawn, isolating this as the actual dominant cost. `EDGE_LENGTH` was
kept at `2000` anyway since a genuinely dense mountain cluster still has
a real, legitimate cost once this constant tax is removed.

## Real bug found and fixed: `drawLine` width>=2 didn't clip to the clip rect at all

A separate correctness bug surfaced during the performance investigation
above: with the terrain's per-frame cost reduced, a long "scribble"/fan of
lines appeared, radiating from the screen edges - both for terrain AND for
the lander's own small model, confirmed by the user to only happen at
`width>=2` (not `width<=1`). Root cause, in `shim/pd_impl_context.h`'s
`pd_impl_ctx_drawLine`: the `width>1` path only ever did a cheap bounding-
box REJECT against the clip rect (skip the draw entirely if it couldn't
possibly touch the clip rect) - if any part of a line potentially
overlapped the clip rect, the WHOLE line got drawn, including a wildly
out-of-range endpoint from an unrelated degenerate near-zero-perspective-
divide case in this game's own math (never fully root-caused at the exact
mechanism level - several attempted fixes inside `WorldToDisplay` itself,
both a wide reject-margin and a tight coordinate clamp with an explicit
NaN check, had ZERO visible effect on the artifact, which is what pointed
the investigation at the DRAWING side instead of the DATA side). The
`width<=1` path already did real segment clipping via
`pd_impl_ctx_clipLineToRect` and never showed this - fixed `width>1` the
same way: clip the segment to the (line-width-padded) clip rect first,
then draw the rotozoomed rectangle from the clipped endpoints. Not pixel-
exact for the rotated rectangle's own edges (which extend a couple of
pixels perpendicular to the segment), but that's a cosmetic sub-pixel
overhang, not an unbounded scribble.

## Real bug found and fixed: `clear()` silently stopped clearing the full screen once any clip rect had ever been set

Even after the `drawLine` fix above, small "leftover pixels" kept
appearing to permanently accumulate at the screen edges no matter what -
surviving even a fix that should have stopped any NEW stray pixel from
being drawn there. The actual root cause was in a completely different
place: `pd_impl_ctx_clear()` respected whatever clip rect happened to be
active, silently shrinking `clear()` down to "clear only the clipped
region" - but real Playdate's `clear()` is documented to unconditionally
wipe the ENTIRE display, ignoring any active clip rect. Since clip-rect
state persists across frames until explicitly changed, and this game's
own `update()` calls `clear(kColorWhite)` BEFORE resetting the clip rect
back to the full 400x240 area each frame, `clear()` was almost always
running under the STALE, NARROWER clip rect left over from the PREVIOUS
frame's 3D-viewport-only `DisplayWorld()` call - meaning the screen-
centering letterbox margin (Vircon32's physical 640x360 screen minus
Playdate's logical 400x240 area, an area no clip rect this game ever sets
legitimately reaches) was **never actually cleared by anything, for the
entire lifetime of the game** - any stray pixel drawn there once (from
the `drawLine` bug above, or any other cause) would sit there permanently,
since nothing could ever erase it again. Fixed by making `clear()`
unconditionally clear the full screen (or full pushContext target),
matching real Playdate's own documented contract exactly, regardless of
clip rect or stencil state. This was the true, final root cause of the
"pollutes the edges" report - confirmed by a completely clean screen
(nothing at the edges at all) across a full aggressive-flight test
sequence once this landed, whereas the `drawLine` clip fix alone had only
ever reduced the artifact, never eliminated it.

## Thin (width=1) diagonal line rendering: kept fast, not exact, per explicit user instruction

`shim/pd_impl.h`'s `pd_impl_drawThinLine` (used for every `drawLine` call
at `width<=1`, which is what this game's terrain lines actually use,
matching the original source's own `width=1`) originally stepped pixel-by-
pixel for diagonal lines specifically, to avoid a real dashing artifact
the naive single-texel rotozoom shows on shallow-angle lines (found and
fixed in an earlier session, `probes/p5_thinline`) - at the cost of one
GPU draw call PER PIXEL of line length. A `width=2` workaround was tried
first in this game (routes through the O(1) rotozoomed-rectangle path
instead) and worked, but the user explicitly asked for genuine `width=1`
lines instead. Shown the actual dashing artifact directly (a temporary
build reverted to the naive rotozoom, screenshotted in this game's own
terrain), the user chose to keep the fast O(1) rotozoom anyway - the
dashing is a real, visible cosmetic defect on shallow-angle lines
specifically, not a correctness or crash issue, and the two real crash/
clipping-class bugs above are already independently fixed. `shim/
pd_impl.h`'s exact, no-dashing implementation is kept as
`pd_impl_drawThinLineStepped` - unused by default now, but available for
any future caller (or a future per-game choice) that needs guaranteed
pixel-perfect connectivity over raw draw-call count.
