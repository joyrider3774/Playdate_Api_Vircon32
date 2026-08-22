# Death Star Shooter — Vircon32 port

A port of the real, previously-unmodified [Death Star Shooter](https://github.com/Darkusagi99/deathStarShooter)
source (`daethstarshooter` per its own `pdxinfo`, by Clement Brandenbourger /
Darkusagi99) - a crank-controlled defense shooter. The Death Star sits fixed
at the center of the screen; enemy starships spawn from the four screen
edges and fly straight toward the middle. The player rotates a turret
around the Death Star via the crank and fires shots (Button A/any button)
to destroy ships before they arrive, against a 60-second round timer with
a live score. ~620 lines across 8 files (`main.c`/`game.h`/`graphics.c`/
`graphics.h`/`input.c`/`input.h`/`physics.c`/`physics.h`) - by a wide
margin one of the smaller, simpler ports in this catalog, similar in scope
to `games/bunnymark`/`games/formula1`.

No native (non-Playdate) Vircon32 sibling port of this game exists anywhere
in this environment (checked first, per this project's own established
practice - `C:\github\deathStarShooter` is the only related directory under
`C:\github\`) - this is original asset-layout work, not a reuse of prior
art.

**Verified working end to end** via the WebEmulator+Puppeteer workflow:
title screen, real interactive gameplay (crank-aimed turret rotation,
firing, starship spawn/approach/collision with score increasing), the
pre-launch countdown, the full round timer running out into a real Game
Over screen, and the restart flow back into a fresh round - see
"Verification" below for the actual screenshots taken and what each one
confirmed.

**Built clean on the first real compile, assemble, and pack attempt** - no
compile-error iteration needed. The real work here was almost entirely
mechanical dialect conversion (see below) plus two real font-asset
decisions (one straightforward reuse of an established technique, one
needing a new tool run) - no shim bugs were found or needed fixing during
this port.

## Scope decisions

- **All 4 real bundled images baked**: `images/welcome.png` (title screen,
  400x240), `images/useTheCrank.png` (crank hint screen, genuinely **420x240**
  in the real, unmodified source asset - 20px wider than Playdate's own
  400px screen; baked and registered at its real, full size rather than
  cropped - see "A real asset quirk, not a bug" below), `images/deathStar.png`
  (100x100, the central rotating sprite), and `images/ships-table-12-12.png`
  (a 120x12 sprite table = 10 stacked 12x12 frames, one per `STARSHIP_TYPES`).
- **Both real bundled fonts baked**: `Asheville-Sans-14-Bold` (the in-game
  HUD/Game-Over font) and `Nontendo-Bold-2x` (the pre-launch countdown
  digit font) - see "Two real fonts, two different bake paths" below.
- **`card/card.png` confirmed skipped, not just assumed**: `pdxinfo`'s own
  `imagePath=card/` marks it as Playdate-launcher-card metadata (the icon
  shown in the system launcher/menu), and grepping the whole `src/` tree for
  any reference to `"card"` returns nothing - it is never loaded by the
  game's own runtime code. Confirmed, not assumed, before excluding it.
- **No sound assets, and genuinely no `pd->sound` calls anywhere** in this
  game's real source (confirmed by grep and by the complete absence of any
  `Source/sounds/`-shaped directory) - a real fact about this game, not a
  gap in this port. `deathstarshooter.xml`'s `<sounds />` is empty, matching
  several other small ports in this catalog (`games/bullethell`).
- **`STATUS_CRANK_DOCKED` checked explicitly, not silently accepted**: this
  shim's simulated crank (`shim/pd_impl_sys_extra.h`) has `isCrankDocked()`
  hardcoded to always return `0`/false - there is no physical crank on this
  platform to ever dock in the first place, matching every other
  crank-using port in this catalog (`games/formula1`, `games/spaceshipment`).
  `update()`'s own `if(isCrankDocked(pd)) gamestate = STATUS_CRANK_DOCKED;`
  check is kept exactly as upstream wrote it (real, unmodified logic) - it
  simply never fires on this platform. This is the opposite of a stuck
  state: `STATUS_CRANK_DOCKED` and `drawCrankOutScreen()` stay fully wired
  and reachable in principle, they just become permanently *unreachable*,
  which leaves nothing trapped or broken. Confirmed via the shim source
  directly (`pd_impl_sys_isCrankDocked()`'s own body and comment), not
  assumed from the header's summary comment, which is worth flagging as
  stale: `pd_impl_sys_extra.h`'s own top-of-file doc comment still says
  "isCrankDocked always returns true" - the actual function, and its own
  adjacent inline comment, both say the opposite (`return 0;`, "no longer
  the truthful default"). Not fixed as part of this port (out of scope -
  a one-line doc comment elsewhere in the shim, unrelated to this game's
  own port), but worth a note for the next person who reads that comment
  and trusts it over the code.

## Dialect changes (see each file's own header comment for specifics)

Every change below is pure syntax/porting mechanics - the actual game
logic (spawn rolls, movement, AABB collision math, the state machine) is
byte-for-byte the same as upstream, just re-expressed in this dialect:

- `#include <stdio.h>`/`<stdlib.h>`/`<pd_api.h>` (angle-bracket includes are
  rejected outright on this platform) dropped/converted to quoted includes.
  Neither stdio.h nor stdlib.h's actual contents were needed - `rand()`/
  `itoa()`/`strcpy()`/`strcat()` all come from `misc.h`/`string.h`, already
  visible via `pd_api.h`'s own transitive includes.
- `M_PI` doesn't exist on this platform at all - `DEGREE_TO_RAD` now uses
  `math.h`'s own `pi` macro (`3.1415926`), the same constant every other
  port in this project uses.
- `sinf`/`cosf` -> `sin`/`cos` - this platform's `math.h` has no
  `f`-suffixed float variants; `float` is the only float type, so `sin`/
  `cos` already ARE the float versions (`physics.c`, `graphics.c`).
- `char timerBuffer[16]`/`scoreBuffer[16]` -> `int[32] timerBuffer`/
  `scoreBuffer` - no `char`-array-of-bytes string type; strings are
  `int[]`, one word per character. Sized up from 16 to 32 words for
  headroom, matching this project's own established buffer-sizing
  convention (see e.g. `games/sokoban`'s `StageSelect` buffer-overflow
  fix in `CLAUDE.md`).
- **`sprintf` doesn't exist on this platform at all** (not even a
  fixed-arity substitute - `pd_api_sys.h`'s own header comment documents
  `logToConsole`/`error`/`formatString` as reduced to single-string,
  no-format signatures, and there's no separate numeric-formatting helper
  either). `"Time : %02d"`/`"Score : %05d"`/`"Score : %07d"`/`"%d"` all
  became `strcpy` + a small new helper, `dss_appendPaddedInt(dest, value,
  width)` (`graphics.c`) - zero-pads a non-negative integer's `itoa()`
  output to the requested field width via a manual loop before `strcat`-ing
  it on. Timer/score are always `>= 0` in this game's own logic (see
  `physics.c`'s `updateBoard`, which clamps `timer` to `0` and immediately
  ends the round the instant it would go negative), so an unsigned-only
  padder is a faithful match, not a simplification.
- `pd->system->error("%s:%i Couldn't load font %s: %s", __FILE__, __LINE__,
  fontpath, err);` / `pd->system->logToConsole("Error loading image at path
  '%s': %s", path, outErr);` -> single pre-built strings via
  `strcpy`/`strcat` (no varargs on this platform at all, and `__FILE__`/
  `__LINE__` don't exist either - VIRCON32_C_DIALECT.md §8's predefined-macro
  table).
- `const char*` -> `int*` throughout (no `const char*`/no plain `char`
  string type - strings are `int[]`/`int*`).
- `static int update(void* userdata);` -> `int update(void* userdata);` -
  `static` is an unsupported keyword on this platform (VIRCON32_C_DIALECT.md
  §2), matching every other port in this project that dropped it.
- `#ifdef _WINDLL __declspec(dllexport) #endif` / `(void)arg;` dropped from
  `eventHandler` - dead code on this platform (`_WINDLL` is never defined,
  no DLL-export ABI concept at all) and a no-op cast statement respectively,
  matching `games/formula1`/`games/stellarator`'s own identical finding.
  `uint32_t arg` -> `int arg` (no `stdint.h`).
- **`struct gameInfo` renamed to `GameInfo`** (game.h) - the ONE genuinely
  interesting naming wrinkle in this port. Upstream reuses the identifier
  `gameInfo` as BOTH the struct TAG and, pervasively, the parameter/local
  variable name in every other file (`struct gameInfo* gameInfo`) - legal
  in real C via separate tag/ordinary-identifier namespaces, but this
  dialect's "a struct's tag name IS its type name, usable bare with no
  `struct` keyword" rule (VIRCON32_C_DIALECT.md §2, confirmed as a
  definition-only keyword by `games/pdxlander`'s own finding) made that
  collision risky enough not to bet on untested. Renamed the TYPE only
  (`GameInfo`) - every actual variable/parameter is still literally called
  `gameInfo`, exactly like upstream; this is a type-name-only rename, not
  a logic change, and every other struct tag in this game (`shoot`,
  `starship`) had no such collision and needed no rename.
- Explicit `(int)` casts added at the two `getTableBitmap(shipsTiles,
  gameInfo->starships[i].type)` call sites - `starship.type` is declared
  `float` in upstream (an existing, harmless upstream looseness - real C
  implicitly truncates a float argument passed to an `int` parameter; this
  dialect's function-pointer-typed calls are checked more strictly against
  the pointed-to signature, so an explicit cast was added rather than
  relying on an implicit conversion never confirmed to work here).
- `DEATH_STAR_SCALE`/`STARSHIP_SCALE`/`DEATH_STAR_CENTER`/`STARSHIP_CENTER`
  changed from integer/`0.5f`-suffixed literals to plain float literals
  (`1.0`/`0.5`) - `drawRotatedBitmap`'s `xscale`/`yscale`/`centerx`/
  `centery` parameters are `float`, and `f`-suffixed literals are rejected
  outright on this platform (a confirmed-but-easy-to-forget dialect trap,
  first hit by name porting `games/retrotime`).
- Explicit `= NULL` initializers added to `graphics.c`'s four bitmap
  globals (`welcomeBitmap`/`crankBitmap`/`deathStarBitmap`/`shipsTiles`,
  bare declarations upstream) and `main.c`'s `int* err = NULL;` - cheap,
  proactive insurance against this platform's NOT reliably guaranteeing
  implicit zero-init for globals the way real C does (a real, previously
  found bug class in this project - see `CLAUDE.md`'s
  `games/pdxlander`/`games/spaceshipment` entries), even though every one
  of these is in practice unconditionally assigned before any code path
  could read it, matching upstream's own safe usage pattern.

## Two real fonts, two different bake paths

Both bundled fonts are baked **black ink on transparent** in their real,
unmodified `Source/fonts/*.png` files (confirmed by direct pixel
sampling - every opaque pixel in both PNGs is exactly `(0,0,0)`) - but
**every single place this game ever draws text is against a
`kColorBlack`-cleared background requesting `kDrawModeFillWhite`** (white
text: the in-game HUD, the Game Over screen, and the pre-launch countdown
digit). A registered custom font on this shim always draws its own baked
ink color regardless of the requested draw mode (a real, previously-
documented limitation hit repeatedly across this project - see
`CLAUDE.md`'s `games/worm`/`games/playing-with-blocks`/`games/pdxlander`/
`games/puzzleland`/`games/retrotime` entries for the same bug class) -
black-on-black would have been completely invisible for every piece of
text in this game. Since EVERY use of both fonts wants white text here
(unlike e.g. `games/puzzleland`, which needed a white background box
because only some of its text needed to be readable over a dark strip),
the simpler fix already established by `games/worm`/`games/retrotime`
applied directly: **recolor the glyph ink to white at bake time** (a
one-off PIL script, alpha channel preserved, RGB forced to `(255,255,255)`
for every non-transparent pixel) instead of touching `graphics.c`'s own
draw calls at all.

- **`Asheville-Sans-14-Bold`**: already contiguous real ASCII order (space
  .. `~`, 32..126) in its own `.fnt` file - the exact same situation as
  `games/bunnymark`'s own `Asheville-Sans-14-Light` (same font family,
  different weight). `tools/fnt_to_widths.py` (unmodified copy) extracted
  the 95 real per-glyph advance widths directly; only the recoloring step
  above was new. Registered at 16 columns x 6 rows (matching
  `games/bunnymark`'s own precedent - only 6 of the source texture's 19
  rows are ever needed for the 95 ASCII glyphs this game draws; the
  remaining accented/Japanese glyphs the real font also ships are simply
  never looked up).
- **`Nontendo-Bold-2x`**: its own `.fnt` file lists glyphs in a CUSTOM,
  non-alphabetical order (`space, A..Z, a..z, 0..9`, then a block of
  symbols in their own order) - the same class of problem
  `games/puzzleland`'s "Mini Sans" fonts hit. `tools/reorder_font.py`
  (unmodified copy of `examples/demo3`'s version) rebuilt a genuine
  ASCII-ordered 16x6 glyph table from it, THEN the recoloring step ran on
  that reordered output. 18 of the 95 printable ASCII codepoints aren't
  present in this font's own real glyph set at all (`# $ & * + < > @ [ \
  ] ^ _ \` { | } ~`) and were left blank by `reorder_font.py` - harmless,
  since this game only ever draws DIGITS through this font (the pre-launch
  countdown number), never any of the missing symbols.

Exact commands used (from `games/deathstarshooter/`):
```
python tools/reorder_font.py assets/fonts/Nontendo-Bold-2x.fnt assets/fonts/Nontendo-Bold-2x-table-20-26.png 20 26 assets/fonts/Nontendo-Bold-2x-ascii.png
python tools/fnt_to_widths.py assets/fonts/Asheville-Sans-14-Bold.fnt
# then a one-off PIL script recolored both the (already-ASCII)
# Asheville-Sans-14-Bold-table-20-20.png and the reordered
# Nontendo-Bold-2x-ascii.png from black to white ink, alpha preserved,
# producing assets/fonts/Asheville-Sans-14-Bold-white.png and
# assets/fonts/Nontendo-Bold-2x-ascii-white.png (the two files actually
# baked by Make.bat)
```

## A real asset quirk, not a bug

`images/useTheCrank.png` is genuinely **420x240** in the real, unmodified
source asset - 20 pixels wider than Playdate's own 400px-wide physical
screen. Real Playdate hardware would silently clip those extra 20px at its
own screen edge; this shim's ROM-texture `drawBitmap` has no equivalent
destination clipping (a documented, general shim limitation - bounding-box
reject only, never true per-pixel destination clipping), so the extra 20px
spill into the Vircon32 letterbox margin instead of being clipped. This is
never actually exercised in this port's own verification (`drawCrankOutScreen`
is permanently unreachable on this shim - see the `STATUS_CRANK_DOCKED`
scope note above), so it has zero practical visual effect here, but is
worth documenting plainly rather than silently "fixing" by cropping a real,
unmodified upstream asset.

## Verification (WebEmulator + Puppeteer)

Standard workflow: static WebEmulator build files + this game's own built
`.v32` copied into a private, session-local scratch directory (never the
shared `WebBuild/` folder - a confirmed, repeatedly-hit hazard in this
project), served with `python3 -m http.server` on a freshly-checked-unused
port, `md5sum`-verified against the just-built ROM via `curl` before
trusting any screenshot. Two Puppeteer scripts drove the actual play
session (`scripts/dss_playtest.js`, `scripts/dss_gameover_playtest.js`) -
keybindings per this project's standard: X = Button A, Q = Button L
(crank-left), W = Button R (crank-right).

1. **`01_welcome.png`** - the real title screen (`images/welcome.png`),
   confirmed rendering correctly: "DEATH STAR SHOOTER" outlined title text
   and "Press any button to start" prompt, both baked into the image
   itself (not drawn text).
2. **`02_gameplay_start.png`**/**`03_after_crank_and_shot.png`** - after
   pressing Button A once, the game correctly entered the pre-launch
   countdown (`gameInfo->timer > 60` branch of `drawGameScreen`), showing
   a single large white digit (`3`, then `2` a moment later) via the
   `Nontendo-Bold-2x` font - confirms the font-recoloring fix worked (a
   registered custom font drawing WHITE, not invisible black-on-black) and
   that the countdown timer itself is really counting down.
3. **`04_gameplay_active.png`** - real interactive gameplay, ~2 seconds
   after firing several shots while holding the simulated crank both
   directions: the Death Star bitmap visibly rotated to a diagonal angle
   (confirming `playerDir`/`drawRotatedBitmap` responding to real crank
   input), ~25+ starships visible approaching from every screen edge at
   their own individually rotated approach angles (`getTableBitmap`
   correctly indexing each ship's `STARSHIP_TYPES` frame), and a live HUD
   reading **`Time :58`** / **`Score :00004`** - the zero-padded HUD text
   renders correctly, the timer is counting down from the real round
   start, and the score genuinely incremented to 4 from real AABB
   shot-vs-starship collisions destroying ships (not a static/fake value).
4. **`05_gameover.png`** - after a full ~66-second session (letting the
   real 60-second `GAME_TIMER` round run out via `INIT_TIMER`=63's
   elapsed-time check, firing periodically throughout to keep exercising
   the update loop under real load) - the real Game Over screen rendered
   correctly: "Game Over !", a final zero-padded 7-digit score, and "Press
   any key to restart", all in white `Asheville-Sans-14-Bold` text on the
   black background. Confirms the `STATUS_PLAY_GAME` ->
   `STATUS_GAME_OVER_STARTING` -> `STATUS_GAME_OVER` transition (an 8-case
   `switch` reached through `setUpdateCallback`, including one genuine
   fall-through case) runs correctly for real, sustained play - not just a
   quick smoke test - with no CPU hang. Worth calling out explicitly: this
   project has previously found a confirmed, reproducible compiler/codegen
   trap where a LARGE (~25+ case) `switch` reached through a callback
   hard-halts the CPU (`games/waternet`'s own finding, see `CLAUDE.md`) -
   this game's switch has only 8 cases, well under that danger zone, and
   this test confirms it runs the full state machine (including the
   fall-through) cleanly through a real ~66-second play session with no
   stall.
5. **`06_after_restart.png`** - after the Game Over screen's own required
   2-second cooldown (`pd->system->getElapsedTime() > 2`, matched via
   `resetElapsedTime()` at the moment the round actually ended) and a
   second button press, the game correctly returned to
   `STATUS_INIT_GAME` -> `STATUS_PLAY_GAME`, showing a fresh pre-launch
   countdown digit - confirms score/timer reset and the restart loop works
   for a second round, not just the first.

No shim bugs were found or needed fixing during this port - the smallest,
cleanest port in this catalog by that measure, matching its small real
source size.
