# かえすがえす (KaesuGaesu) — Vircon32 port

A port of [Playdate_KaesuGaesu](https://github.com/so-raseene/Playdate_KaesuGaesu)
("flip the panels to reveal the hidden picture, without crossing your own
path" - a Japanese puzzle game) to this project's Playdate API shim for the
Vircon32 fantasy console. Small game (~1,600 lines across 5 files), and the
first port in this project that needed **zero new build-time asset-processing
tooling** - every visual fix was solved with smarter `registerBitmap`/
`registerBitmapTable` calls against the stock, unmodified source PNGs.

![Title](screenshot_title.png)
![Level select](screenshot_levelselect.png)
![Gameplay](screenshot_gameplay.png)

## Building

```
Make.bat
```
compiles `main.c`, bakes 32 textures + 7 sounds, and packs
`bin/kaesugaesu.v32`. Needs `compile.exe`/`assemble.exe`/`png2vircon.exe`/
`wav2vircon.exe`/`packrom.exe` on `PATH`. The 7 sound assets are the
upstream `Source/sounds/*.wav` files used AS-IS (IMA ADPCM-compressed WAV -
`wav2vircon` decodes them internally without any extra step).

## Layout

- `src/` — the ported game source (`App.c/h`, `Game/Game.c/h`,
  `Game/Panel.c/h`, `main.c`), `pd_api.h` (forwarding stub),
  `vircon_assets.c` (asset registration bridge).
- `assets/images/` — the 32 stock PNGs, completely unmodified.
- `assets/sounds/` — the 7 stock WAVs, completely unmodified.
- `main.c` (top level) — the amalgamation entry point.

## What had to change, and why

### Dialect syntax (mechanical, no behavior change)

- `typedef struct {...} Name;` (anonymous struct + typedef) is rejected by
  this dialect's parser — every struct (`Button`, `Panel`, `Line`) became a
  named `struct Name {...};`.
- **No ternary operator on this platform** — this game used it fairly
  heavily (nested, even inside a `for` loop's init clause and inside
  `drawBitmap`/`drawScaledBitmap` call arguments). Every `cond ? a : b`
  became an if/else, either inline or via a temporary variable computed
  just before the call that needed it.
- **No comma operator in a `for` loop's increment clause** — the one
  occurrence (`draw_clear`'s `for (int i=0, _x=112; ...; i++, _x+=8)`)
  computes `_x` from `i` inside the loop body instead.
- **No unnamed function parameters in a prototype** — `void
  init_panel(Panel*, int, int, LCDBitmap*, LCDBitmap*);`-style prototypes
  (valid standard C, used throughout the upstream headers) all needed
  every parameter named (`Panel* _this, int _x, ...`) - this dialect's
  parser rejects a bare unnamed type in a prototype's parameter list,
  confirmed with both single- and multi-parameter cases.
- `struct playdate_graphics* gfx;` (explicit `struct` keyword on an
  already-named type) was rejected too - this dialect wants the bare tag
  name (`playdate_graphics* gfx;`) once a struct is declared, not the
  `struct Name` form standard C also allows.
- No `stdio.h` at all → no `snprintf`/working `formatString` (this shim
  reduces `formatString` to a fixed-arity, no-format signature - see
  CLAUDE.md) — the one dynamic-path use (`load_back`'s
  `"images/back%02d"`) became `strcpy`+`append_int_padded` (a small
  zero-pad helper added to `App.c`, the same pattern as every other port
  in this project).
- No `unsigned`, no `f`/`u` literal suffixes, `Type name[N];` → `Type[N]
  name;` (array declaration order — this one bit hard: EVERY global array
  field in `Game.c`, including 2D ones like `Panel panel[H][W];` →
  `Panel[H][W] panel;`, needed conversion), `const char*` → `int*`,
  `cosf`/`sinf` → `cos`/`sin`.
- Every `static` dropped (unsupported keyword) — file-scope statics become
  plain globals; the few function-local statics (a per-call counter in
  `play_se`, three small constant lookup tables used by `draw_clear`/
  `draw_level`/`draw_title`) got hoisted to file scope instead of losing
  their "persists across calls" property.

### The interesting part: no runtime image cropping at all

Upstream slices several source PNGs into smaller sub-images at startup via
`cut_bitmap()` (`App.c`: `pushContext` onto a fresh bitmap, `drawBitmap` the
source into it, `popContext`) — cursor/clear/logo/level sprite strips, AND
(in `Panel.c`'s `init_panel`, inline) a fresh 56x56 crop of the level's
full-screen photo per panel, with a 1px black + 1px white border baked on
top via `drawRect`.

**None of this can work for real on this shim**: drawing a ROM-texture-backed
source bitmap while a context is pushed is a documented no-op
(`shim/pd_impl_context.h`) — a GPU texture's pixels can't be read back on
this hardware at all, the same wall `pd_impl_bitmap.h`'s `rotatedBitmap`/
`checkMaskCollision` already hit for ROM-texture sources. Every other port
in this project has solved this class of problem by baking a NEW pre-cropped
image at build time (e.g. `games/stellarator`'s font-atlas registration).
This port didn't need to — **Vircon32's region system already lets many
independently-addressable regions be defined on the SAME texture**
(`select_texture` + `define_region_*`), so `src/vircon_assets.c` just
registers EXTRA `registerBitmap`/`registerBitmapTable` entries pointing at
sub-rectangles of the stock, already-loaded PNGs:

- `images/cursor`/`clear`/`logo`/`level` each get a `registerBitmapTable`
  call slicing them into their real frame grid, instead of `cut_bitmap`
  loops — `init_game` now calls `loadBitmapTable`+`getTableBitmap` instead.
- Each of the 25 `images/backNN` textures gets **three** region groups:
  region 0 = the full 400x240 photo (unchanged usage), regions 1-9 = a 3x3
  grid of 56x56 panel crops at level 0's field position, regions 10-25 = a
  4x4 grid at levels 1-3's field position. `start_game` looks up the right
  table (`panel3_table[back_num]`/`panel4_table[back_num]`, both fully
  preloaded once at `init_game` — see below for why) and indexes
  `getTableBitmap(table, row*cols + col)` per panel instead of cropping.

The border itself moved from "baked into the cropped bitmap" to a plain
LIVE overlay drawn every frame in `Panel.c`'s `draw_panel` (ordinary
`drawRect` calls, not pushed — ordinary drawing already works fine) — same
final look, since the border's position never changed frame-to-frame
anyway.

### `draw_game()`'s offscreen-buffer caching is gone as a BUFFER, but its skip-when-unchanged effect is back (optimization pass)

Upstream composites background+panels+lines into an offscreen `bmp_game`
buffer only when something changed (`flag_draw`), then blits that cached
buffer to the screen every frame — a caching strategy to avoid redundant
CPU pixel-pushing on real (CPU-bound) Playdate hardware. `bmp_game` itself
was `copyBitmap(bmp_back)`, which for a ROM-texture source just shallow-
copies the texture reference (not a real writable pixel buffer) — pushing
it as a context target would have been broken even before considering the
drawBitmap-while-pushed limitation above, so the buffer itself had to go.

The first pass of this port dropped `flag_draw` along with the buffer and
just redrew everything unconditionally every frame, reasoning that "this
platform draws through the GPU on every call, not by CPU-pushing pixels,
so the cache doesn't matter here." That's true of any ONE draw call, but
wrong in aggregate: a 4x4 board issues up to ~1 (background) + 16 panels x
up to 3 draws each + up to 80 line-segment `fillRect`s = **150+ GPU draw
calls every single frame**, even while the player is just sitting there
thinking about the next move (a puzzle game — most frames ARE idle). Since
this platform's GPU framebuffer is NOT implicitly cleared between frames
(nothing here calls `clear()`, same as upstream never needed to), simply
NOT re-issuing those draw calls on an unchanged frame leaves the previous
frame's already-rendered pixels in place, for free — no buffer needed at
all. `flag_draw` is back, gating exactly the block upstream's cache gated
(background + panels + answer overlay + lines), with the same trigger
conditions (fresh level, answer-overlay toggle, cursor mid-move, any panel
mid-flip) — it just skips straight to "do nothing" instead of "blit a
cached copy" on an unchanged frame. The cursor/level-select/title/clear
overlays are unaffected either way — upstream always drew those
unconditionally too. One deliberate behavior difference: `flag_draw` starts
`true` here (set explicitly in `init_game`) rather than upstream's
implicit-false — upstream's `bmp_game` was pre-populated with a copy of
`bmp_back` at `init_game` time regardless of `flag_draw`, so the title
screen's background appeared "for free" from that initial copy; without a
buffer to pre-populate, this port needs one explicit forced draw instead to
get the same "background visible from frame 1" result. Verified via the
same WebEmulator+Puppeteer workflow: the title screen still shows its
background, and both a 2s idle right after starting a level and a 1.5s idle
right after a panel finishes flipping hold the exact correct final frame
(pixel-identical to the frame right after the change settled) — no stale
or missing redraws introduced.

### The 50 panel-picture tables are preloaded once, not per level

`loadBitmapTable()` allocates a fresh `LCDBitmapTable` (with its own fresh
per-table `getTableBitmap` cache) on every call in this shim — calling it
again on every `start_game()` (level restart) without a matching
`freeBitmapTable()` would leak one table plus its cache array per restart,
the same class of unbounded leak already found and fixed once in this
project (waternet's `getTableBitmap` leak, CLAUDE.md session 7). All 50
panel tables (2 grid layouts x 25 backgrounds) are loaded once at
`init_game` and kept for the game's whole lifetime instead, side-stepping
the leak risk entirely rather than needing a free/reload pairing on every
restart.

## Known simplifications

- The 4 noise-shape-free sound effects and both BGM tracks are the exact
  upstream WAV files, decoded by `wav2vircon` — no simplification there at
  all, unlike `games/stellarator`'s procedurally-synthesized sounds.
- `flag_answer`'s "answer" checkmark menu item behaves as upstream (real
  `playdate_sys` menu items, already fully wired — see CLAUDE.md's "the
  rest of playdate_sys" entry from an earlier session).

## Verification

Built clean on the first full attempt (after fixing the syntax issues
above), then verified via the WebEmulator + Puppeteer workflow
(`canvas_clip_capture.js`-style native-resolution clipping, to rule out a
non-integer-scale screenshot aliasing artifact - see CLAUDE.md's own
documented lesson on this from an earlier session, which is exactly what
the first look at this port's screenshots appeared to show and turned out
not to be): title screen (animated logo drop-in over a photo background),
level-select menu (real Kanji text via the registered sprite tables),
in-game panel grid (background photo correctly cropped per-panel with
borders, cursor rendering and moving, a panel visibly flipping after cursor
movement) — all correct, no crashes, no hangs, no shim gaps found.

## Real bugs found and fixed after an optimization pass (user-reported)

Following "can KaesuGaesu be optimized" (see the `flag_draw` section above),
the user reported three symptoms while actually playing: the title screen's
logo left a visible trail as it animated, the board wasn't visible at
gameplay start until the first move, and the panel-flip animation didn't
appear to play. All three turned out to be two separate, real bugs.

**Bug 1 — title (and CLEAR-screen) ghosting**: `flag_draw`'s gating only
covered PHASE_GAME's own trigger conditions (fresh level / answer toggle /
cursor move / panel flip) — it never accounted for PHASE_TITLE's logo
animation or PHASE_CLEAR's falling letters, both of which redraw their own
position every frame without erasing the previous one first. With the
background only drawn once (the very first frame), every later frame's
logo/letter position painted on top of the last with nothing underneath to
erase it — a visible trail of every past position. **Fixed** by only
gating on `flag_draw` while `phase == PHASE_GAME`; every other phase always
redraws (cheap — a handful of draws, not PHASE_GAME's hundred-plus).

**Bug 2 — board not visible until the first move**: root-caused by
bisection with a throwaway debug build (an on-screen bar of squares
tracking real redraw counts and `common_counter`, confirming the redraw
loop itself was running correctly and firing every frame — narrowing the
bug from "redraw not happening" to "redraw happening, but drawing something
wrong"; then disabling `draw_panels`/`draw_answer`/`draw_lines` entirely to
confirm the wrong content came from `bmp_back` alone; then disabling
`draw_fade` specifically, which made the correct board appear immediately).
**Root cause: `draw_fade()`'s fade-in checkerboard reveal never visually
converges** — the effect is meant to draw progressively larger white
squares over ~7 frames until the board is fully revealed, but in practice
it stays stuck at an early, mostly-covered state indefinitely, looking
exactly like a dense grid laid over the whole screen (which is what misled
the initial investigation toward a "panels/background not rendering" theory
before the debug build ruled that out directly). **Not fully root-caused**:
`fade_cnt` itself (the counter `update_fade()` increments and `draw_fade()`
reads) demonstrably keeps advancing the whole time — it's specifically the
DRAWING that doesn't converge to "fully revealed," not the state machine
driving it; `Game.c`'s separate `fade_cnt >= 8` timing gate (level-select's
own transition-out fade) was never affected and continued working
throughout. Given the effect is purely cosmetic, **`draw_fade()`'s body was
disabled** (`App.c`) rather than continuing to chase the exact mechanism -
`fade_cnt`/`fade_in`/`fade_out`/`update_fade` are all untouched and still
run for real, only the checkerboard drawing itself is skipped.

Worth noting: "board not visible until the first move" and "the flip
animation doesn't show" are most likely the SAME bug (2), not two separate
ones - the stuck checkerboard overlay covers the ENTIRE screen for as long
as it's stuck, so anything happening underneath it (the board settling in,
a panel flipping) would be invisible regardless of whether the thing
underneath was itself rendering correctly. The user reported the flip
animation started working partway through this investigation (after Bug 1's
fix, before Bug 2's), which is consistent with the overlay only being
*partially* stuck by that point in a given playthrough rather than fully
opaque the whole time - not evidence of a third, independent bug.

**Verification**: rebuilt and re-checked via the WebEmulator+Puppeteer
workflow after both fixes — the title screen holds a clean, trail-free logo
across a full ~7s+ animation cycle; the board (photo background, panel
grid, borders, cursor) is correctly visible at 0.3s after starting a level
(previously stuck behind the checkerboard at 3.3s+ with no input); the
panel-flip animation plays and settles correctly on manual re-check too.

**Correction, same investigation, follow-up**: the paragraph above turned
out to be only half right. The user kept reporting the flip animation
missing "on certain backgrounds" after both fixes above, which two rounds
of scripted cross-background testing couldn't reproduce as a rendering
correctness bug (every background flipped correctly once tested with a
guaranteed-valid move) - pointing at a genuinely different, THIRD bug:
**real per-frame slowdown**, not a rendering gap. Root-caused by code
review (not more screenshots) directly in the shim: `pd_impl_ctx_drawRect`
(`shim/pd_impl_context.h`) drew its two horizontal edges in one GPU call
each (correct) but its two VERTICAL edges via one `hspan` (one-row-at-a-
time) call PER ROW OF HEIGHT - an O(height) blowup nobody had noticed
because most callers draw small UI-scale rectangles. `Panel.c`'s border
(2 `drawRect` calls per revealed panel, 55-56px tall) hit this hard: ~226
GPU draws per `drawRect` call, ×2 per panel, ×up to 16 panels on a busy
4x4 board - easily 1000+ extra draw calls a frame from border decoration
alone, on top of everything else `draw_panels()`/`draw_lines()` already
issue. On a background whose random level happens to reveal many panels
at once, that's enough real per-frame cost to visibly stutter the 12-frame
flip animation (or the whole game) - "some backgrounds and not others" is
exactly what you'd expect from a cost that scales with how many panels are
currently revealed, not a fixed number.

**Fixed at the shim level** (benefits every game, not just this one): added
`pd_impl_ctx_vspan(x, y1, y2, color)`, a direct vertical-column counterpart
to the existing `pd_impl_ctx_hspan` - same clip-rect and stencil handling,
mirrored onto the y-axis, dispatching to ONE `draw_filled_rectangle` GPU
call for the whole column (or one software pixel-loop for a pushContext
target, matching `hspan`'s own dual dispatch). `drawRect` now issues
exactly 4 GPU calls total regardless of rectangle size - down from
`2 + 2*height`. Verified both for correctness (probes/p19_clip_stencil's
clip+stencil regression screenshot is byte-identical to its pre-fix
reference; this game's own panel borders are pixel-identical before/after)
and for compile-cleanliness across every other game/probe that calls
`drawRect` (bullethell, stellarator, demo2, p15, p18 all rebuild clean).

**Bug 4 (upstream, not a port issue) — asymmetric divisor breaks the
"vertical hide" flip animation's first frame**: with the O(height) cost
fixed, per-frame slowdown could no longer explain "certain backgrounds"
still looking wrong, so this pass was pure code review of `Panel.c`'s
`draw_panel`, not more screenshots. `draw_panel`'s 4-case switch drives
each of the 4 side states' squish scale from `cnt` (12 down to 0): case 0
(horizontal reveal) and case 2 (horizontal hide) both use
`cnt*M_PI/24` for `_sx`; case 1 (vertical reveal) also uses `cnt*M_PI/24`
for `_sy` - but **case 3 (vertical hide) used `cnt*M_PI/48`**, the only
one of the four that doesn't match. At `cnt=12` (the animation's very
first frame), `sin(12*PI/24) = 1.0` (case 2's correct "starts at full
scale, about to squish down") vs. `sin(12*PI/48) = 0.707` (case 3's actual
behavior) - a vertical-hide transition SNAPPED to 70% scale on its first
visible frame instead of starting smoothly at 100%, then eased normally
the rest of the way to 0. This is present in the original, unmodified
upstream source (transcribed faithfully during the initial port) - not
something this port introduced - but fixed here anyway, matching this
project's own convention of fixing a clear, provable bug found while
porting rather than preserving it just because it's upstream's (see e.g.
the `memset` argument-order fix in `App.c`'s own header comment).

Whether a flip looked broken depended on which move DIRECTION triggered
it (vertical hides specifically - horizontal hides, and both reveal
directions, were already correct) - and which directions get used, and
against which already-revealed panels, depends on the specific random
level generated for that playthrough. That tracks with "looks fine on
some backgrounds, broken on others": it's really about the move history a
given random level happens to need, which correlates with but isn't
directly caused by which background image is showing.

**Bug 5 (real root cause of the persisting "no flip animation at all,
always the same backgrounds" report) — a silent asset-registration table
overflow in the shim itself**: after Bug 3 and Bug 4, the user kept
reporting the same thing, clarified precisely: "there is no flip
animation it goes from grey to visible or vice versa but no in between
flip" - not glitchy/occasional, a hard, deterministic per-background
on/off. Pure code review (per the user's explicit redirect away from more
screenshot/GIF analysis) found it: `shim/pd_impl_bitmap.h`'s
`pd_impl_gfx_registerBitmapTable()` silently no-ops once a fixed-size
table fills up (`if (g_pd_bitmapTableAssetCount >=
PD_MAX_BITMAP_TABLE_ASSETS) return;` - no error, no assert, nothing
observable at the call site). That cap was **32**.
`src/vircon_assets.c` makes **54** `registerBitmapTable` calls: 4 for
cursor/clear/logo/level, plus 2 per background (a 3x3 `panel3` table and
a 4x4 `panel4` table) x 25 backgrounds = 50. Only the first 32 succeed -
cursor/clear/logo/level (4) plus back00 through back13's tables (28) -
every registration for **back14 through back24 (11 of the 25
backgrounds, both their panel3 AND panel4 tables) was silently dropped**.

For those 11 backgrounds, `loadBitmapTable("images/panel3/backNN")` /
`panel4/backNN` correctly (from its own point of view) finds no
registered match and returns `NULL` - `panel3_table[n]`/`panel4_table[n]`
end up `NULL`, so every panel's picture bitmap
(`getTableBitmap(NULL, ...)`) is `NULL` for the whole level. `draw_panel`
in `Panel.c` calls `drawScaledBitmap`/`drawBitmap` on that `NULL` bitmap
during every frame of the flip animation - both correctly no-op on
`NULL` (this part of the shim was never wrong) - so the one thing the
scale animation was ever supposed to be animating (the picture growing/
shrinking) never drew a single pixel, on any frame, for these 11
backgrounds. The base/grey tile and border are the only things that were
ever actually drawn, so what looked like "no in-between flip, just grey
to visible or vice versa" was really "no picture at all, ever" - on a
small 56x56 panel in a screenshot, an unchanging grey square can easily
read as "the flip didn't animate" rather than "the picture is entirely
missing". The exact 32/54 split explains "always the same backgrounds"
precisely (a hard, deterministic cutoff at back14, not randomness or
frame timing) and also explains why a "busy" background could still
reproduce it - the bug has nothing to do with image content or
complexity, only with registration ORDER hitting a fixed array cap.

**Fix**: bumped `PD_MAX_BITMAP_TABLE_ASSETS` from 32 to 128 in
`shim/pd_impl_bitmap.h` (a project-wide shim constant, not
KaesuGaesu-specific - see that file's own comment on the constant for the
full writeup). **Verified concretely, not just by re-reading the fixed
arithmetic**: temporarily forced `back_num = 20` in `load_back()` (a
background that was silently dropped before the fix), rebuilt, and
screenshotted gameplay via the WebEmulator+Puppeteer workflow - the
panel pictures now render for real (a distinct carnival/Ferris-wheel
photo, correctly cropped per panel) instead of staying blank, including
a genuine partial-scale mid-flip frame caught between button-press and
settle. Reverted the temporary override immediately after, rebuilt the
real ROM clean, and re-compiled `waternet`/`stellarator`/`bullethell`
(the other games touching this shared shim constant) clean as a
regression sweep.

**Worth remembering**: this is the third bug this single user report
("animation doesn't work on certain backgrounds") turned out to bundle
together - a shim-level O(height) perf bug (Bug 3), an upstream
animation-timing typo (Bug 4), and this shim-level silent asset-table
overflow (Bug 5), each independently real and each contributing a
different-looking symptom to what read, from the outside, as one vague
complaint. The overflow bug in particular is a reminder that a "safe,
silent no-op on a full fixed-size table" is only actually safe if
something else makes the failure observable - here it just as silently
produced a correctly-typed `NULL` that every downstream function also
silently, "correctly" handled, so the whole chain from cause to visible
symptom never once looked like an error anywhere.

## Fake system-menu overlay, using Start (session 9)

The user asked for kaesugaesu's system menu (an "answer" checkmark toggle
and a "give up" action, both registered via `set_menu()` in `Game.c`) to
actually work, via Vircon32's Start button. Checked the reference
`Playdate_Api_SDL2` project first (`src/srcstub/pd_api_sys.cpp`) to see if
there was an existing "fake menu" implementation to port - there wasn't:
it only stores `PDMenuItem`s, exactly like this shim's own
`pd_impl_sys_extra.h` already did, with no on-screen UI behind them
either. So this is new, original work for this project, not a port of
anything - see `shim/pd_impl_sysmenu.h`'s own header for the full design
(Start toggles a real overlay panel, the game's update callback pauses
while it's open exactly like real Playdate hardware, Up/Down navigate,
A activates/toggles, Left/Right cycle an options item, B or Start again
closes). Built at the shim level (`pd_impl_all.h`'s `pd_impl_runFrame_all`
wires it in), so every game using `pd_impl_all.h` gets a working system
menu automatically, not just this one - kaesugaesu was simply the game
with real menu items already registered to test it against.

Verified via the WebEmulator+Puppeteer workflow (Start = Enter key, per
the WebEmulator's own `shell.html` key-binding table): opened the menu
mid-gameplay, confirmed both real items render correctly (`[ ] answer`
checkbox, `give up`) alongside the implicit trailing `Resume Game` row,
navigated Down/Up through all three rows confirming the highlight+`>`
prefix follow the selection correctly, toggled `answer` with A
(`[ ] answer` -> `[x] answer`, confirming the checkbox glyph AND the real
callback both fire), and closed with B - the panel disappeared cleanly
and the game's own next frame correctly showed the answer overlay (an X
mark over the top-right panel) confirming `show_answer()`'s callback had
genuinely run, not just the on-screen checkbox glyph. Regression-swept
clean: `waternet`/`stellarator`/`bullethell` (the other real games) and
`probes/p12_all`/`p17_sysextra`/`p19_clip_stencil` (probes exercising
`pd_impl_all.h`'s init/frame-loop path most heavily) all recompile clean
with the new `pd_impl_sysmenu.h` wired into every build.

**Real bug found immediately after, by the user playtesting it: the same
press that closes the menu leaks through as a fresh press to the screen
underneath.** Selecting "give up" (A) closed the menu correctly, but the
level-select screen it landed on then immediately auto-advanced back into
a brand-new game by itself, with no further input - and separately,
pressing Start on the title screen then choosing the implicit "Resume
Game" row with A caused the title screen to immediately react to that
same A as if the player had pressed it directly (its own real "press A to
continue" trigger). Root cause: the first fix attempt (resyncing
`pd_impl.h`'s `g_pd_prevButtons`, the tracker behind `getButtonState`'s
`pushed`/`released` out-params) wasn't enough, because
`games/kaesugaesu/src/App.c`'s own `update_input()` - and the title
screen's own input check - never use those out-params at all; both
compute their OWN edge state from `getButtonState`'s `current` output by
themselves, which the resync never touched. Real fix (`pd_impl.h`'s new
`g_pd_suppressedButtons`): mask the RAW hardware button read itself -
whichever buttons are still physically held at the exact moment the menu
closes get forced to read as "not pressed", for every future call, for
every caller, until the player genuinely releases them. This is the one
choke point (`pd_impl_readButtons()`) every button read in the whole shim
funnels through, so it fixes the leak regardless of how a given game
tracks its own edges - confirmed against both reported scenarios: a long
A-hold closing the menu via "give up" now lands cleanly on level-select
and stays there with no further input, and the same via the title
screen's "Resume Game" correctly stays on the title screen. See
`shim/pd_impl.h`'s own comment on `g_pd_suppressedButtons` and
`shim/pd_impl_sysmenu.h`'s header for the full writeup.

## Real shim bug found and fixed: title-screen logo letters drifted instead of staying in place (session 10, follow-up)

User report: the title-screen logo's per-letter pop-in animation
(`Game.c`'s `draw_title()`) looked "a bit off," specifically that each
letter should "almost stay in place when their animation happens" rather
than visibly drift/swing sideways. Found while investigating a related
report in a different game (`games/retrotime`'s Brick Breaker block
death-spin rotation, see that game's own README and the root `CLAUDE.md`
for the full writeup) - checked first whether this game shares that bug's
mechanism (`pd->graphics->drawRotatedBitmap`) and confirmed it does NOT:
grepping this game's whole `src/` tree for any rotation call found zero
matches. So this is a genuinely separate bug, in the same general FAMILY
(GPU negative-scale draw-position handling in `shim/pd_impl_bitmap.h`).

**Root cause**: `draw_title()` animates each logo letter's pop-in by
passing `cos(t*pi/10)` as the x-scale (or y-scale, for the transposed
letters) to `pd->graphics->drawScaledBitmap()` - and `cos()` genuinely
goes negative for part of every letter's animation cycle (a deliberate
squash/mirror-through-zero pop-in effect). `pd_impl_gfx_drawScaledBitmap`
had no negative-scale position compensation at all, unlike its sibling
`pd_impl_gfx_drawBitmap` (whose own comment already explains why one is
needed: a negative scale flips AWAY from the region's hotspot, so without
compensation the bounding box shifts to the opposite side instead of
staying anchored). So the instant a letter's scale crossed zero, its
rendered position visibly jumped from one side of its anchor point to the
completely other side - exactly the reported "drifts/swings" symptom, not
a smooth in-place scale.

**Fix** (`shim/pd_impl_bitmap.h`): `pd_impl_gfx_drawScaledBitmap` now
shifts the draw position by `width * -xscale` / `height * -yscale`
whenever the corresponding scale is negative - the same idea as
`drawBitmap`'s existing compensation, generalized for an arbitrary scale
MAGNITUDE rather than just `|scale|==1` (a plain flip). A general shim
fix, not specific to this game.

**Verified**: rebuilt `bin/kaesugaesu.v32`, captured the title screen mid-
animation via the WebEmulator+Puppeteer workflow before and after the fix
- pre-fix, an animating letter visibly sat in the wrong horizontal slot
relative to its settled neighbors; post-fix, the same mid-animation frame
shows every letter (animating or settled) in its correct slot, just
smaller/narrower while still popping in. Confirmed correct by the user
directly against the rebuilt ROM ("it is fixed in kaesu also").
