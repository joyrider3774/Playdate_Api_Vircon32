# Bullethell — Vircon32 port

A port of [playdate-bullethell-c](https://github.com/) - a crank-aimed 2D
bullethell prototype (d-pad movement, crank-aimed auto-fire, wave-based
enemy/powerup spawning) built directly on the real Playdate C API. Verified
working end to end: HUD text (HP/Wave/Score), player movement/firing,
enemy spawning + triangle rendering, collisions (score/HP updates), all
confirmed via the WebEmulator+Puppeteer workflow.

Unlike `games/cranktheworld` (its own custom platform layer, dropped from
this project as too heavy a port for the payoff) this game calls `pd_api.h`
directly, the same shape of port as `games/waternet` - and it shows: this
one **built clean on the first real compile attempt**, no images/sounds to
bake, ~800 lines total. The real work here was two things upstream never
had to think about: no `printf` family exists on this platform at all, and
the crank - this game's core mechanic - had never been genuinely simulated
anywhere in this shim before.

## Real shim improvements made during this port (benefit every future game)

- **A real simulated crank** (`shim/pd_impl_sys_extra.h`,
  `pd_impl_all.h`) - `getCrankAngle()`/`getCrankChange()`/`isCrankDocked()`
  were pure stubs (always 0 / always 0 / always docked) since day one -
  fine for every prior port (waternet never touches the crank; cranktheworld's
  own crank usage was optional/supplementary), but a hard gap for a game
  whose core mechanic IS crank-aimed firing. Vircon32 has no analog stick
  at all, so it's simulated via the L/R shoulder buttons (real Playdate
  hardware has none - `PDButtons` has no L/R at all, so they're entirely
  free to repurpose), advancing 4 degrees/frame while held, polled once
  per real frame alongside the existing button-callback poll.
  `isCrankDocked()` now returns false, matching a genuinely-simulated,
  always-available crank.
- **`pd_impl_gfx_registerFont()` generalized from a single-row glyph strip
  to a `columns`x`rows` grid** (`shim/pd_impl_text.h`) - the same fix
  `registerBitmapTable` already needed during the waternet port, for the
  same reason: a 95-glyph ASCII font at any real cell width exceeds
  Vircon32's 1024px max texture dimension as a single strip (95 * 12px =
  1140px), so a real font texture needs a grid layout, which the original
  registerFont implementation didn't support at all. `probes/p18_fonts_bitmaps`
  (the only other registerFont caller) was updated to the new signature and
  re-verified pixel-identical to its previous reference screenshot.

## A real Playdate system font, not just the BIOS fallback

Every text-capable probe/game before this one used either the BIOS font or
a hand-made tiny test glyph atlas. This port uses the REAL Playdate system
font (`Roobert-10-Bold`, sourced from `Playdate_Api_SDL2`'s own
`Source_bullethell/System/Fonts/` - a real Panic-shipped font, already
exported as a glyph-table PNG + `.fnt` metrics file, the same assets a real
Playdate build of this game would use). `tools/fnt_to_widths.py` parses
Panic's own plain-text `.fnt` metrics format (NOT the proprietary binary
`.pft` glyph format - still out of scope, see `pd_impl_text.h`'s own notes)
to pull real per-glyph advance widths, producing a genuinely proportional
font instead of a fixed-width fallback - see `src/font_data.h`.

## No printf/snprintf on this platform

Vircon32 has no `stdio.h`/format-string functions at all. `draw_hud()`'s
`snprintf`-built strings (`"HP:%d Wave:%d Score:%d"`, etc.) were rewritten
using `string.h`'s real `itoa` plus `strcpy`/`strcat` (`appendInt()` in
`src/game.c`) - the same technique `games/waternet/src/printfuncs.c`
independently arrived at (that one hand-rolled its own integer formatter;
this one uses Vircon32's own native `itoa` directly since it was available
and simpler).

## Dialect changes, mechanical (see each file's own header comment for specifics)

`static` dropped throughout (unsupported keyword - see cranktheworld's
README for the general finding, first hit there); no `stdint.h`
(`uint8_t`/`uint32_t` -> `int`); `typedef enum {...} PowerupType;` -> `int`
+ `#define` constants (this project's established dodge for the
int->enum implicit-conversion restriction); `typedef struct {...} X;` ->
plain `struct X`, no typedef; array-function-parameter sugar
(`Bullet bullets[MAX_BULLETS]`) -> plain `Bullet*`; `(void)expr;` casts
(cosmetic upstream, silencing "unused result" warnings) dropped entirely -
this dialect's own warnings are harmless, nothing to silence;
`__declspec(dllexport)`/`#ifdef _WINDLL` dropped (Windows-DLL-export ABI
concept, dead code here); `enum { SCREEN_W = 400, ... };` -> `#define`s.

## A real, load-bearing performance bug found and fixed (not upstream's fault)

First build ran but appeared to hang: two independent WebEmulator runs
produced bit-identical PARTIAL frames (grid drawn only halfway through),
and the user separately reported real CPU pegged at 100% - too consistent
across independent runs to be a screenshot-timing artifact, and confirmed
by an actual resource-usage report, not just a visual guess.

**Root cause**: `draw_world()` draws grid lines spanning the FULL
2000-unit arena every frame, unconditionally, regardless of camera
position - fine on real Playdate hardware (`drawLine` is a fast hardware
primitive there, cost independent of length) but catastrophic here:
`shim/pd_impl.h`'s `width<=1` line-drawing path
(`pd_impl_drawThinLine`) issues **one GPU draw call per pixel of the
line's length**, with no viewport clipping at all - a well-documented,
deliberate tradeoff of this shim (see that file's own comments) that
becomes a real problem the moment a game draws lines much longer than
what's actually visible. With 25 vertical + 25 horizontal 2000-unit grid
lines plus a 2000x2000 border rect every single frame, that's up to
~100,000+ wasted GPU draw calls/frame - many times over Vircon32's own
~250,000-instruction/frame budget, on grid content that's 80%+ off-screen
at any given camera position.

**Fixed** in `draw_world()` (not the shim - this is the game's own
responsibility, the same clipping any competent scrolling-camera game
would want on any platform): grid lines and the arena border are now
computed against the camera's current visible viewport - only the ~5-6
lines actually crossing the screen are drawn at all, and each is clipped
to at most `SCREEN_W`/`SCREEN_H` steps (not the full 2000-unit arena).
Re-verified visually after the fix: HUD text, player, bullets, and
(after a longer wait) enemy triangles all render correctly and the game
progresses normally (HP/Score updating across screenshots) with no more
stuck-frame symptom.

**Worth remembering**: this project's per-pixel-stepped thin-line
technique (`pd_impl_drawThinLine`) is fine for typical UI-scale lines
(explicitly noted as such when it was written), but a game drawing lines
whose length can vastly exceed the visible screen - a large scrolling
world's grid/reference lines being the obvious case - needs to clip
those lines itself; this shim has no automatic line-length/viewport
cost-control of its own.

## Follow-up shim optimization: axis-aligned thin lines are now O(1), not O(length)

Found while looking for further wins after the above game-level fix:
`pd_impl_drawThinLine` (`shim/pd_impl.h`) steps pixel-by-pixel ONLY to fix
dashing on genuinely DIAGONAL thin lines (`draw_primitives.h`'s own
`draw_line()` rotozoom-stretches a single region, which point-samples
with visible gaps at shallow angles - the original reason this function
exists at all). A perfectly horizontal or vertical line has no diagonal
to alias in the first place, and `draw_primitives.h` already ships exactly
the right O(1) primitives for that case -
`draw_horizontal_line`/`draw_vertical_line`, one `set_drawing_scale` +
one `draw_region_zoomed_at` regardless of length - just never wired into
`pd_impl_drawThinLine`. Added a fast path there: `dy==0` or `dx==0` now
takes one GPU draw call total instead of one per pixel of length, with
diagonal lines falling through to the existing (unchanged) per-pixel path.

This benefits every future game, not just this one - grid lines, UI
dividers, borders, and any axis-aligned line are all common. Verified
pixel-identical output (same BIOS white-pixel region, same top-left
hotspot, same inclusive endpoints) via `probes/p5_thinline` (both its
horizontal and diagonal test lines re-screenshotted, still solid, no
dashing introduced) and a full regression sweep (`examples/demo2`,
`games/waternet`, `probes/p19_clip_stencil`, this game) all compiling and
(where visually re-checked) rendering identically to before.

## A second real bug, same root cause, found from a user report + screenshot: off-camera entities drew into the letterbox margin

After the grid-line fix, the user spotted stray marks (a full-height
vertical line, isolated dots, enemy triangles) appearing OUTSIDE the
grid's own edge - in the black letterbox area Vircon32 centers the 400x240
logical screen within (640x360 physical). Root cause: `update_bullets()`
only ever culls a bullet when it leaves the 2000x2000 ARENA (its own
documented behavior, upstream and unchanged) - nothing anywhere culled a
bullet/enemy/pickup for merely leaving the CAMERA'S 400x240 VIEW into that
arena, which is the common case (most of the arena isn't on screen at any
given moment). Real Playdate hardware clips draw calls to the screen
automatically; Vircon32 has none of that for these primitives - an
"off logical Playdate screen" entity was still landing somewhere on the
physical 640x360 canvas, specifically the letterbox margin, fully visible
there since nothing stops it.

**Fixed** in `draw_world()` (same file, same general fix shape as the grid
lines): bullets/enemies/pickups are now skipped entirely (no draw call
issued at all) when outside the camera's current view plus a small
16-unit margin (so an entity straddling the edge doesn't visibly pop in
or out). Re-verified visually: no more stray marks anywhere outside the
grid's own boundary, across multiple screenshots as the game continued to
progress (`HP:5 Wave:2 Score:10` by this point, confirming normal ongoing
play, not a reset/frozen state).

**Worth remembering for any future port drawing a world larger than the
screen**: this shim has NO automatic screen-space clipping for
`drawLine`/`fillRect`/`drawRect`/etc at all (confirmed twice now, grid
lines and entities) - a game with a scrolling camera must cull what it
draws itself, the same discipline real Playdate hardware would reward for
performance but not strictly require for correctness there, since its
GPU clips for free. Here, skipping the draw call is the only way to get
both correct visuals AND acceptable performance.

## Superseded: the fix moved into the shim itself, for real, for every primitive

The game-level workaround above was real and worked, but the user asked
directly whether this could be fixed once in the shim instead of every
game having to defend against it - a good question, since real Playdate
hardware never needs this from a game at all (the physical LCD is always
a hard clip). It can, and now is: `shim/pd_impl_context.h` gained a
render-target-aware effective clip rect that EVERY graphics primitive now
respects by default, not just the ones a game happens to think to guard.

**`pd_impl_ctx_effectiveClipRect()`** (new) is the single source of truth:
the current render target's own bounds (the real screen's 400x240
Playdate-space, or an off-screen `pushContext`-ed bitmap's OWN
width/height when one is active - explicitly NOT clipped to the screen
size, since a game legitimately draws into bitmaps larger than the
screen) intersected with the game's own `setClipRect`, if any. Every
rect-decomposable primitive (`fillRect`/`drawRect`/`fillTriangle`/
`fillEllipse`/`setPixel`/`clear`, via `pd_impl_ctx_hspan`) and every
bounding-box-reject primitive (`fillPolygon`/`drawEllipse`/
`drawRoundRect`/`fillRoundRect`/`drawBitmap`/`tileBitmap`/
`drawScaledBitmap`/`drawRotatedBitmap`/`drawText`/`drawTextInRect`, via
`pd_impl_ctx_boxVisible`) now routes through it - previously these only
clipped when a game explicitly called `setClipRect`, which almost none
do, so in practice NOTHING was ever clipped by default before this.

**`drawLine` got real segment clipping, not just a reject**: a bounding-box
reject alone does nothing for a line whose bbox always overlaps the
screen - a vertical grid line spanning the whole 2000-unit arena has a
bbox that trivially contains any 240-tall camera window, so it was never
rejected even when 90% of its length was invisible. `pd_impl_ctx_drawLine`
now does real Liang-Barsky segment-vs-rect clipping (same technique
`pd_impl_sprite.h`'s line-vs-sprite ray queries already used, adapted
for a clip rect) for `width<=1` lines before drawing, shortening the
segment to its actually-visible portion so the per-pixel-stepped cost
(`pd_impl_drawThinLine`) is bounded by what's on screen, not the
original length. `width>1` lines (one rotozoomed draw call regardless of
length, so no per-pixel cost to bound) keep the cheaper bounding-box
reject.

**Two real bugs found while building this, both caught by re-screenshotting
after each change rather than assuming a shim-level fix is automatically
correct:**
1. The first version of `effectiveClipRect` compared a caller's RAW,
   pre-`setDrawOffset` coordinates against fixed `[0,LCD_COLUMNS)` screen
   bounds - correct only when the draw offset is `(0,0)`. A scrolling
   camera (this game sets a large nonzero offset every frame) meant world-
   space coordinates in the thousands never fell within the unadjusted
   check, clipping away EVERYTHING - grid, HUD, player, all of it, caught
   immediately from a screenshot showing a blank page. Fixed by shifting
   the clip bounds by the current draw offset instead of comparing raw
   coordinates against a fixed range (see the function's own comment for
   the exact derivation).
2. `pd_impl_ctx_fillRect`/`drawRect` iterated the caller's FULL requested
   height unconditionally before any per-row clipping happened - the same
   "iteration count not bounded by visibility" shape of bug `drawLine` had,
   just for rect height instead of line length. This game's own
   2000-tall arena border rect cost ~2000 loop iterations every single
   frame regardless of camera position, discovered only once the drawLine
   fix was verified working and the SAME symptom (HUD/player vanishing
   after a few seconds, not immediately) reappeared - a reminder that
   fixing one instance of a systemic bug doesn't mean every instance is
   fixed. Fixed by clipping the row RANGE against the effective clip rect
   before the loop starts, mirroring the drawLine fix's shape exactly.

**The earlier per-game workaround was then reverted** (not kept
redundantly) for entity culling and per-line Y-range clipping - the shim
now handles both correctly on its own. What WAS kept, at the user's
request: `draw_world()` still only iterates the ~5-6 grid line X/Y
positions actually near the camera (instead of all 25), since even a
correctly-clipped-to-nothing `drawLine` call still costs a real function
call - the shim fix makes the full 25-line sweep SAFE to skip, not wrong
not to. Each line drawn is still the full arena-spanning one; the shim
clips its actual drawn length on its own now.

Re-verified after all of this: `HP:2 Wave:2 Score:40` after a 30-second
run, 4 enemies rendering at their correct positions, no stuck frame, no
stray marks outside the grid - confirms the fix holds for real, sustained
play, not just an early screenshot.

**Audited and fixed, following up on a direct "any more optimizations in
the shim?" ask**: `fillTriangle` (`pd_impl_ctx_fillTriangleRaw`),
`fillEllipse` (`pd_impl_ctx_fillEllipse`), and `tileBitmap`
(`pd_impl_ctx_tileBitmap`) all had the exact same class of bug as
fillRect/drawRect - unconditionally iterating the caller's full requested
size (triangle height, ellipse height, tile count across a region) before
any clipping happened, rather than clipping the iteration range itself
first. `tileBitmap` was the least obvious of the three but arguably the
most dangerous in practice: it's specifically for tiling a small bitmap
across a large area (a scrolling background being the textbook use case),
so a game tiling across a world larger than the screen - exactly this
game's own arena shape, just with a bitmap instead of grid lines - would
have hit the identical bug pattern the moment it used a bitmap-based
background instead of vector grid lines. All three fixed the same way:
clip the row range (triangle/ellipse) or tile index range (tileBitmap)
against `pd_impl_ctx_effectiveClipRect()` before the loop starts, not
just inside it. Verified via a new probe
(`probes/p21_tilebitmap`, tiling a 32x32 bitmap across a 4000x4000
region - ~15,625 tiles unclipped) - no hang, clean evenly-spaced visible
tiling - plus a full regression sweep (every probe/game/example in the
project) compiling clean and `examples/demo2` (exercises fillTriangle and
fillEllipse directly) re-screenshotted pixel-identical to its prior
reference.

Every `playdate_graphics` drawing primitive in this shim now clips its
actual WORK (not just its correctness) to what's visible, not just what
was requested - the same standard real Playdate hardware holds to for
free.

## One more, unrelated to clipping: off-screen sprites now skip their draw function entirely

Found from a direct "any other optimizations, unrelated to this?" ask.
`pd_impl_sprite.h`'s `drawSprites()` called every active+visible sprite's
`drawFunction` unconditionally, regardless of where the sprite actually
is - real Playdate hardware skips a sprite's draw function ENTIRELY when
its bounds don't overlap the display at all (a documented real SDK
behavior, not just a performance nicety - some real games rely on it to
avoid expensive per-sprite work for anything off-camera). This shim had
no such check: a sprite scrolled far off-screen in a camera-following
game still had its full draw function invoked every frame. Not
bullethell's own bug (this game doesn't use the sprite system - it draws
everything directly), but a real, general shim gap any future
sprite-based scrolling game would hit.

Fixed with a bounding-box check (draw-offset-aware, matching
`pd_impl_context.h`'s own derivation for the same reason) right before
the `drawFunction` call - any graphics calls a draw function makes are
already safely clipped by the fixes above regardless, so this only saves
the wasted function call and whatever per-sprite work happens before
those calls (frame/animation selection, etc), while also making
off-screen-sprite behavior match real hardware for the first time.
Verified via `probes/p19_clip_stencil` (exercises sprite drawing with
per-sprite clip rects and stencils directly) re-screenshotted
pixel-identical to its prior reference, and `games/waternet`'s own
real gameplay (its cursor is sprite-drawn) re-verified rendering
correctly - neither uses a scrolling camera, so this is confirmation of
"no regression for on-screen sprites," not a demonstration of the
off-screen case (no current game in this project has an off-screen
sprite to observe skipping).

## Looked at, but not changed (no concrete case to justify the risk)

- **`markUpdatedRows()` is still accepted-but-ignored**
  (`shim/pd_impl_framebuffer.h` - documented in that file's own header
  since it was written): the raw-framebuffer present step always re-scans
  all 240 rows for color runs, even when a game only touched a handful of
  rows and told this shim exactly which ones via `markUpdatedRows`. This
  is a real, quantifiable amount of avoidable work in principle, but
  **no game or probe in this project currently uses the raw framebuffer
  API at all** (`probes/p14`/`p15` are the only callers, and neither
  exercises partial updates) - implementing "track and only re-scan dirty
  row ranges" correctly (unioning multiple dirty ranges, resetting
  per-frame, handling the "never marked, first use" case) is real,
  non-trivial surface area to get right with no current caller to verify
  the fix against. Left as a documented, known opportunity rather than
  an unverified speculative change - matches this project's own standard
  of fixing what's demonstrated, not what's merely theoretically possible.
- **Redundant GPU state writes** (`set_multiply_color`/`select_texture`/
  `select_region` reissued even when unchanged from the previous draw
  call): plausible in principle - VIRCON32_C_DIALECT.md's own §16.2 notes
  hardware `out` register writes have real cost - but auditing and
  correctly caching GPU state across the dozens of call sites that touch
  these three registers (bitmaps, text, every vector primitive, sprites)
  is a much larger, higher-regression-risk undertaking than anything
  fixed this session, for a benefit that's real but unmeasured. Not
  pursued without a concrete case showing it actually matters - the same
  standard applied to `markUpdatedRows` above.
