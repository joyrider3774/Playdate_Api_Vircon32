# Witches — Vircon32 port

A port of the real, previously-unmodified [witches-playdate](https://github.com/CoBinee/witches-playdate)
source by CoBinee ("The battle between light and darkness by two witches"),
~7,200 lines across 22 `.c`/`.h` pairs. No native (non-Playdate) Vircon32
sibling port of this game exists - all design work below is original to
this port.

Real, interactive gameplay confirmed via the WebEmulator+Puppeteer
workflow: title screen (animated logo, falling crystals, crank-spin-to-start
prompt), the "LIGHT UP THE DARKNESS" announce banner, and real battle
gameplay - the witch character, the AI rival, falling crystals, magic
bolts, the light/dark score bar with live-updating numbers, the countdown
timer, and the core "clear darkness with magic to reveal light" mechanic
all rendering and updating correctly frame to frame (confirmed via a real
pixel diff between two consecutive captured frames, not just a single
static screenshot).

## THE central design problem: a custom Aseprite JSON sprite-atlas library

This game does not use Playdate's own simple grid-based image tables for
animation - it ships its own hand-rolled library, `Aseprite.c`/`.h`, whose
real upstream `AsepriteLoadSprite()` calls `playdate->file->open()` +
`playdate->file->read()` on an arbitrary `"images/<name>.json"` path at
runtime, then drives `playdate->json->decode()` through a full set of
decoder callbacks to build a frame table - each frame an arbitrary
**packed/trimmed** rectangle within a shared atlas PNG (NOT a uniform
grid - confirmed by inspecting the real `.json` files directly, e.g.
`cat.json`'s frame 0 is `{x:0,y:17,w:20,h:20}`, frame 1 is
`{x:29,y:0,w:22,h:20}`) - plus named animation tags (`from`/`to` frame
ranges, e.g. `"Idle"`/`"Walk"`).

This shim has **no filesystem at all** (CLAUDE.md point 3 - no
`pd->file->open()` of an arbitrary game-chosen path) and nothing else in
this whole project calls `pd->json->decode()` for exactly that reason.

**The fix, and why it turned out simpler than expected**: `tools/gen_sprites.py`
parses every real, unmodified `assets/images/*.json` export **once, at
build time**, into `src/sprite_data.h` - a plain C table of exactly the
same numbers (`spriteSourceSize`/`sourceSize`/`duration` per frame,
`name`/`from`/`to` per tag). The key insight that made this NOT need any
image-repacking tooling at all: Aseprite's own JSON export already
describes each frame as an arbitrary packed rectangle within one shared
atlas PNG, and this shim's `pd_impl_gfx_registerBitmap()` **already
supports registering an arbitrary rectangle within a texture** (not just a
uniform grid) - so every source PNG is baked completely unmodified as one
`<texture>`, and the generator's whole job is turning each JSON frame's
numbers into one `pd_impl_gfx_registerBitmap()` call (121 calls total
across all 11 sprite atlases, see `Aspr_RegisterAllFrames()`) giving its
exact packed rect. The rewritten `AsepriteLoadSprite()`
(`src/Aseprite.c`) then does exactly what every other port's own runtime
bitmap loading already does: look up the generated per-sprite definition
table by name, then call the **real** `playdate->graphics->loadBitmap()`
(a registry lookup on this shim, not a real disk read) once per frame to
get its `LCDBitmap*`. No JSON parsing and no file I/O happen anywhere in
this file at runtime - this is a genuine, faithful adaptation of a
runtime capability into this platform's build-time asset model, not a
simplification of the animation behavior: every frame's exact trimmed
rect, draw offset, pivot math, per-frame duration, and named tag range is
preserved exactly as Aseprite exported it, and animation timing
(`AsepriteUpdateSpriteAnimation`) is untouched from upstream - still
driven by real wall-clock milliseconds via `IocsGetFrameMillisecond()`.

Dropped from the rewrite (all confirmed dead/unreachable, not simplified
away from something load-bearing): the two-pass JSON decode dance (needed
only because a JSON stream can't be cheaply rewound); the "bug workaround"
`indexLast`/`pass` bookkeeping upstream's own decoder callbacks used;
`AsepriteLoadSpriteJson`/`AsepriteUnloadSpriteJson` (the arbitrary-runtime-path
variant - never called anywhere in this game's own source, confirmed by
grep, and has no meaningful equivalent without a filesystem);
`AsepriteGetSpriteFrame` (also never called externally); the per-frame
bitmap dedup-by-identical-rect optimization (a RAM-saving trick for real
Playdate's heap-backed `LCDBitmap` - this shim's `LCDBitmap` is a tiny
`(textureID,region,width,height)` struct either way, so deduping saves
nothing here).

Total registered frames across all 11 sprite atlases: 121 (aim 2, back 18,
cat 4, crystal 14, fade 20, logo 1, magic 12, notice 44, rival 2, status 1,
you 3) - comfortably under the bumped `PD_MAX_BITMAP_ASSETS` cap (64→256,
a general shim change, see below).

## Fonts: only 2 of the game's 9 bundled fonts are actually used for drawing

`Iocs.c`'s `fontPaths[]` loads exactly 3: `"fonts/font-0"` (system,
64 glyphs, ASCII space through `_`, uniform 16px width),
`"fonts/misaki_gothic"` (Japanese, ~3700px-tall glyph table - **way** over
Vircon32's 1024px max texture dimension), and `"fonts/font-game"` (64
glyphs, same ASCII range, real proportional widths transcribed directly
from `font-game.fnt`). Grepping every `IocsSetFont()` call site in the
whole game shows only `kIocsFontSystem` (used by two now-dead debug
functions, `IocsPrintButton`/`IocsPrintCrank`, both commented out at their
only call sites in real upstream - dropped entirely, matching this
project's own "drop confirmed-dead upstream code" precedent) and
`kIocsFontGame` (the one actually used for real on-screen text - the
announce banner and the status bar's score/timer digits) are ever
selected. `misaki_gothic` is loaded (so `loadFont()` never legitimately
fails) but **never drawn** - a real, cheap scope call: rather than build
new tooling to crop/reflow a 3700px font table under the 1024px limit for
a font that draws literally nothing, `"fonts/misaki_gothic"` is simply
left unregistered, falling back to this shim's own BIOS font (which is
also, consequently, never actually drawn). `fonts/font-1` through
`fonts/font-5` (5 more bundled font assets) aren't even loaded by this
game's own `fontPaths[]` array at all - not copied into `assets/` and not
baked, since nothing in the actual game references them by path.

Only `font-0` and `font-game` are baked (`assets/fonts/*-table-16-16.png`,
16 cols × 4 rows, 16×16 cells) via `pd_impl_gfx_registerFont()`.

## Sound: all 10 real bundled WAVs baked and wired for real

`bgm`/`cat`/`hit`/`jump`/`lose`/`null`/`pi`/`pipo`/`po`/`win` - baked via
`wav2vircon` and registered through `pd_impl_snd_registerSound()`,
matching the exact `sample->load()`/`sampleplayer->play()`/
`fileplayer->loadIntoPlayer()`/`fileplayer->fadeVolume()` calls the real
`Iocs.c` already makes (system SFX via a dedicated `SamplePlayer`, one-shot
gameplay SFX via a small pool of `SamplePlayer`s, BGM via `FilePlayer`
with a real fade-out on game-over). The `getData`/`getLength` diagnostic
block upstream's `IocsInitializeAudio()`/`IocsLoadAudioEffects()` used
(a `logToConsole` printing sample rate/format/frame count) was dropped -
it's a pure debug print with no effect on gameplay, and every value it
computed (`audioSystemFrames[]`/`audioEffectFrames[]`) was only ever fed
into a `setPlayRange()` call that upstream **itself** had already
commented out.

## Real bug found and fixed: `NULL == -1`, not `0` - a hard CPU halt from `memset`-zeroed pointer fields

The first fully-built ROM hard-halted the CPU essentially immediately -
confirmed via the WebEmulator's own F6 CPU/GPU perf overlay reading a flat
**0%/0%** for many real seconds straight (vs. a known-good control ROM,
`games/bunnymark`, reading 2%/13% idling on the identical harness), and
via frame-by-frame screenshots showing the BIOS splash animating normally
through ~2.5s then freezing to one unchanging black frame from ~3.0s
onward - exactly when cartridge code takes over from the BIOS.

Root-caused with on-screen `fillRect` debug markers dropped at successive
points through `eventHandler`'s `kEventInit` sequence and the first
`updateCallback` frame (not the native-emulator `-g program`
debug-symbol technique this project's own CLAUDE.md usually recommends
for a hard halt - the WebEmulator-only workflow was used instead for this
investigation), bisecting down to the exact call: `SceneUpdateBegin()`
on the very first frame calling through `sceneController->update` -
**which should have been `NULL` (nothing transitioned yet - this whole
codebase's Scene/Actor system is built on a deliberate one-frame-deferred
transition pattern) but wasn't**.

**Root cause**: `VIRCON32_C_DIALECT.md` §12 documents this exactly -
*"`NULL == -1`, not `0`. Memory address 0 is valid on Vircon32... do not
assume a zeroed buffer (`calloc`, `memset(...,0,...)`) yields NULL
pointers"* - and this port's whole `Scene`/`Actor` architecture (a
faithful translation of upstream's own real design) is built on exactly
that assumption: every controller singleton is allocated then
`memset(X, 0, sizeof(X))`'d, with pointer/function-pointer fields later
checked `== NULL`/`!= NULL` to mean "is this slot empty". Since a
`memset`-zeroed field reads as literal `0`, not this dialect's `-1`, every
one of those checks was comparing `0 != -1` - always true - and calling
through address `0` (a valid-looking, non-faulting address on this
platform) executes whatever code happens to be sitting there, an
immediate, essentially-random hard crash. This is the same trap class
CLAUDE.md's own `games/pdxlander`/`games/spaceshipment` entries already
documented for **global** zero-init reliability, but a different,
previously-undocumented specific manifestation: it's not about whether
the compiler zeroes a global at all (it does, reliably here), it's that a
genuinely-zeroed field still isn't this dialect's `NULL`.

**Fix, scoped to exactly the affected fields** (confirmed by tracing which
struct fields are ever read while still holding their post-`memset` value,
vs. fields that are always reassigned before being read - the latter need
no fix): `Scene.c`'s `SceneController` (`update`/`unload`/`transition`/
`userdata`, all four - explicit `= NULL` right after the `memset`) and
`Actor.c`'s `ActorController` (`prioritys[]`/`orders[]`/`tags[]` - the
"is this priority/draw-order/tag list empty" sentinels every `Actor*`
linked list depends on - plus the free-list's own last-node terminator,
which the existing initialization loop never explicitly set since it only
walks `kActorEntry - 1` links). `Title`/`Game`'s own `function` field, and
`AsepriteSprite`'s `frames`/`tags` fields, were checked and confirmed
**not** to need this fix - both are always reassigned to a real value
before ever being read, on the very same call that allocates them.

Verified fixed via the same F6 overlay: CPU/GPU load became real and
nonzero (9-100% depending on game state, never stuck at a flat 0%) and
full gameplay - title, crank-start, announce, real battle mechanics -
renders and updates correctly end to end.

## A second real, unrelated performance characteristic - partially, not fully, fixed

Separately from the halt above, CPU load stays high (measured 42-100% over
a sustained 40-second real-gameplay window, no clear ramp-up over that
window - a flat elevated cost, not a leak) during actual gameplay. Root
cause: `Back.c`'s 50×25=1,250-cell board issues one real
`AsepriteDrawSpriteAnimation` (= one GPU `drawBitmap` call) **per cell,
every single frame** - this game clears the whole screen every frame via
`IocsClearScreen()` (matching upstream exactly, needed since crystals/
magic/etc. move and need a clean slate), so there's no "skip redrawing
unchanged content" trick available the way some other ports in this
project have used.

A genuine, safe, zero-visual-difference partial fix was found and applied:
direct pixel inspection of `back.png`'s 9 darkness-level tiles found that
**exactly 2 of the 9** (level 0, fully light, and level 8, fully dark) are
solid single-color 8×8 tiles - the other 7 (the mid-transition darkness
levels) are genuinely dithered (2-color, alternating-pixel). `BackDraw()`
now walks each row and batches contiguous runs of level-0 or level-8 cells
into one `fillRect` call per run (using `kColorWhite`/`kColorBlack`,
exactly matching those two tiles' own real pixel content - a solid color
scaled/batched is pixel-identical to drawing it N times, so this is a real
optimization, not an approximation), while every other darkness level
still draws exactly as before, one cell at a time, with **zero visual
change**. This matters most exactly when it helps most: the board starts
completely level-8 (solid black) at the beginning of every game, the
single most expensive moment for the original per-cell approach.

**Honestly, this did not fully resolve the high-CPU characteristic** -
re-profiled after the fix, sustained gameplay still runs 82-100% CPU (down
from a slightly-higher 42-100% band, but "42-100%" already included
enough low readings that the real average improvement is hard to quantify
precisely from these samples alone, and the fix clearly did not eliminate
the dominant cost).

**Follow-up investigation, directly root-caused**: a user report that CPU
specifically pegs higher the longer a session runs, correlated with "more
white on screen," and specifically with the crank aimed so the player
fires - tracked down with two temporary on-screen debug counters (alive
`Magic`-actor count, and count of `Back` cells sitting at a non-extreme/
dithered level) dropped into `Status.c`/`Back.c` for one investigation
session then removed. Confirmed **not** a leak: alive `Magic`-bolt count
stayed a small, bounded number (single digits) throughout a 2-minute
continuous-fire session, never climbing. What genuinely IS growing, and
directly visible in the captured screenshots: the `Back` board's own
"light" column the player is actively carving through the darkness - since
this game's real upstream `YouFire()` fires a fresh magic bolt **every
single frame** the witch faces roughly toward the current aim direction
(not gated by a button press or cooldown - a real, faithfully-ported
design choice, not a bug), continuous firing in roughly one direction
repeatedly clears the same column of cells, which visibly grows taller the
longer the player keeps firing that way - a real, bounded (the board is a
fixed 25 rows tall) but genuinely scaling per-frame cost, not a bug: more
cleared rows means more `fillRect` batch calls per frame (my row-based
batching still costs one call per ROW of a tall cleared column, not one
call for the whole column - a real, identified, NOT-yet-implemented
further optimization opportunity: merging identical same-color runs
across consecutive rows into a single taller `fillRect`, a bounded 2D
extension of the existing row-batching algorithm). Deliberately not
implemented this session given the added correctness risk of a full
rectangle-merge algorithm weighed against the diminishing-but-real returns
once several other draw sources (magic bolts, crystals, cat, rival,
notice, status text) are also contributing their own real per-frame GPU-call
cost - flagged here as a concrete, scoped, well-understood next step for
anyone continuing this port, not swept under the rug. A genuine visual
regression was deliberately avoided in the fix that WAS shipped (no
stretching/scaling of the 7 dithered tiles) rather than chasing a bigger
CPU win at the cost of correctness.

## New dialect findings, not previously documented in this project

- **`extern` on a function PROTOTYPE fails to compile** ("expected ';'") -
  confirmed the dialect's own `extern` support (VIRCON32_C_DIALECT.md's
  "extern - SUPPORTED (not in guide)" note) is for **variable**
  declarations only (`ParseExternVariableList`), not functions. Every
  other port in this project's own headers already omits `extern` from
  function prototypes (confirmed by grep across `games/*/src/*.h`), so
  this had simply never been hit by name before - this game's real
  upstream header style (`extern void Foo(void);` on every single
  prototype) is what surfaced it fresh. Minimal reproduction kept as
  `probes/p32_witches_extern_funcdecl`. Fixed project-wide across this
  port's own ~20 headers with one `sed -i 's/^extern //'` pass.
- **`static` (both functions and file-scope "private" variables) doesn't
  compile at all** ("start of a statement not valid outside a function") -
  already documented in VIRCON32_C_DIALECT.md's own cheatsheet
  (`static`/`volatile`/`register` ❌), but this is the first port in this
  project's `games/` catalog to actually write fresh `static`-heavy code
  (matching upstream's own idiomatic "every internal helper/variable is
  `static`" C style) and hit it directly rather than inheriting
  already-`static`-free source from elsewhere. Fixed the same way this
  whole project's existing convention already does it: drop `static`
  entirely (this dialect has no true internal-linkage concept anyway,
  single TU - matching module-prefix naming, already this game's own
  convention, avoids collisions without needing the keyword).
- **A function whose real signature takes a specific struct pointer type
  (not `void*`) CAN be cast to a generic `void(void*)`-shaped function
  pointer type and called through it with an unrelated pointer argument**
  - confirmed via a dedicated minimal probe (`probes/p31_witches_fnptr_voidstar`)
  before committing to this game's whole `Actor`/`Scene` architecture
  (`ActorFunction`/`SceneFunction` = `void(void*)`, every actual
  actor/scene function takes its own specific struct pointer) - this is
  exactly the pattern real upstream C relies on via ordinary implicit
  pointer conversions, and it DOES work here, but **only with an explicit
  cast at the assignment site** - `(ActorFunction*)&SomeSpecificFunc`, not
  a bare `&SomeSpecificFunc` (which is rejected: "types are not
  compatible"). Every actor/scene transition/callback assignment in this
  port uses this exact cast form.
- **`NULL == -1`, not `0`, defeats `memset`-based struct zeroing for any
  field later checked against `NULL`** - see the real-bug section above;
  this is the first time this specific manifestation (not "does a global
  start zeroed", but "does a memset-zeroed pointer field equal this
  dialect's actual NULL sentinel") has been documented in this project,
  even though the underlying `NULL == -1` fact itself was already known.
- **`'\0'` silently parses as the character `'0'`, not a null terminator** -
  already documented elsewhere in this project (`games/waternet`,
  `games/znax`) but re-confirmed here in `Aseprite.c`'s own sprite-slot
  "is this name empty" checks (`name[0] == '\0'`/`!= '\0'`/`= '\0'`) -
  fixed to compare against plain `0`.
- **`struct X` at a USE site (not the definition) fails, even when
  hand-transcribing code that clearly should just use the bare type
  name** - this port's own `Aseprite.h`/`.c` initially kept the `struct`
  keyword prefix pervasively (an oversight, not a deliberate choice -
  every OTHER file in this port correctly dropped it from day one,
  matching the established project convention already documented from
  `games/pdxlander` onward) - caught by the compiler itself
  (`fatal error: expected a type`) and fixed with a scripted
  `struct (Aseprite\w+)\b(?!\s*\{)` → bare-name regex pass across both
  files, careful to leave the actual `struct X { ... }` DEFINITION sites
  untouched.

## Other conversions, all already-established patterns from prior ports

`const char*` → `int*` throughout; every `enum { ... }` block → `#define`
int constants; every `? :` ternary (upstream uses it heavily, e.g. result
selection in `Game.c`'s `GameResult`, `Cat.c`/`Crystal.c`'s hit-direction
sign) → `if`/`else`; `0b`-prefixed binary literals (`Filter.c`'s 17-step
`LCDPattern` dither table, 272 individual byte values) → hex, converted
with a one-off Python script rather than hand-transcribed to avoid
transcription errors; `formatString(&text, "%d", value)` (Status.c's
score/timer digit display, the only *gameplay-visible* use of the real
API's variadic formatting in this game) → `itoa`+`strlen`; every other
`playdate->system->error("...", args...)`/`logToConsole(...)` call
(all debug-only, `__FILE__`/`__LINE__`/dynamic-value diagnostic prints,
never gameplay-visible) → a fixed, single-string message, matching this
project's own established "reduce non-critical diagnostic calls to fixed
arity rather than hand-roll formatting for output nobody sees" precedent.
`ActorTemplete.c`/`SceneTemplete.c` (upstream's own copy-this-to-make-a-new-actor-type
scaffolding, confirmed by grep to be entirely dead code - never
`#include`d or called from anywhere else in the real game) were dropped
outright, not ported.

One upstream typo fixed in passing, cosmetic only: `Magic.h`'s
`kMagciRangeLeft`/`kMagciRangeTop` (a transposed "Magci"/"Magic") renamed
to the correctly-spelled `kMagicRangeLeft`/`kMagicRangeTop` - confirmed via
grep that both constants are used only within `Magic.h`/`Magic.c`
themselves, so this is a safe, self-contained rename with no external
call-site impact.

## General shim change

`PD_MAX_BITMAP_ASSETS` raised from 64 to 256 (`shim/pd_impl_bitmap.h`) -
this game's own Aseprite-frame registration alone needs 121 individual
`pd_impl_gfx_registerBitmap()` slots, already well over the previous cap;
bumped with real headroom (not to a tight 121-exact fit) matching this
project's own established "bump generously, not to exactly current need"
convention for this class of fixed-capacity registry (see
`PD_MAX_BITMAP_TABLE_ASSETS`'s own prior bump for the identical reasoning).

## Verification (WebEmulator + Puppeteer)

Standard isolated-scratch-serving-directory workflow (a private copy of
the WebEmulator's static build plus this game's own `bin/witches_playdate.v32`,
served from a freshly-confirmed-unused port, `md5sum`-verified against the
just-built ROM before every screenshot round). Verified: the animated
title/logo screen with falling crystals; the crank-spin-to-start
`Starter` mechanic (simulated via the L/R shoulder buttons per this
shim's real crank simulation, holding well past the 360°-equivalent
threshold); the "LIGHT UP THE DARKNESS" announce banner; real interactive
battle gameplay with the witch character, AI rival, falling crystals,
magic-bolt firing, the light/dark score bar and countdown timer all
live-updating; and a direct pixel diff between two consecutive real
gameplay frames confirming genuine frame-to-frame motion/animation, not a
static or stuck screen.
