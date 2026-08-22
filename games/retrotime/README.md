# RetroTime — Vircon32 port

A port of [RetroTime](https://github.com/joyrider3774/RetroTime) (a collection
of 8 retro arcade mini-games for Playdate - Invaders, Brick Breaker, Toady
(Frogger), Snakey, Bubble Buster (Pang), Block Stacker (Tetris), Color
Invasion (Ram-It), Faster Dave (Fast Eddie) - playable in 3 game modes: Retro
Carousel, Lives, Time Attack) to the Vircon32 fantasy console, built on this
project's shim (`../../shim/`). Real, previously-unmodified upstream C source
(~12,700 lines across `CGame`/`Common`/`CImage`/`CSprites`/`CFont`/`CAudio`/
`CInput`/`CTween`/`Vec2F`/`Intro`/`TitleScreen`/`SubScoreScreen` plus all 8
`games/CGame*` mini-game modules), the real bundled Roboto-Regular fonts (7
sizes), and all real upstream graphics/sound/music assets. By line count this
is the biggest port in this project so far.

Verified working end-to-end via the WebEmulator+Puppeteer workflow: title
screen (real font, cursor-highlighted menu), Select Game Mode screen (with
full mode description text), Select Game screen (with per-game description
and current high score), and real interactive gameplay (Invaders: enemy
formation rendering, player movement, shooting, a bullet destroying an enemy
and the score bar updating 0 -> 10 live).

## Scope: no QR-code / online score submission

The original game has a `src/scoresubmit/` subsystem (`qrcodegen.c`/
`pdqr.c`/`base64.c`/`hmacsha1.c`/`teeny-sha1.c`/`scoresubmit.c`) that
generates a QR code so a player can submit their Retro Carousel high score to
an online leaderboard from `SubScoreScreen.c`'s own `view == 1` branch. This
was cut entirely, per explicit task scope (not a technical limitation this
platform couldn't handle - both HMAC-SHA1 and a QR encoder are pure integer
math and would probably even compile here): `scoresubmit/`, `SubScoreScreen.c`'s
QR view/`submithighscore`/`codekey.h` machinery, and the "SUBMIT YOUR
HI-SCORE ONLINE" UI entry point are all gone. `games/retrotime/src/
SubScoreScreen.c` is a close adaptation of the real, already-shipped native
Vircon32 sibling's own `SubScoreScreen.h` (see below) — which independently
made the exact same cut for its own reasons — rather than a from-scratch
removal; the Results screen itself (final/per-game score, high-score
comparison, medal icons) is fully real and unaffected.

## A real, already-shipped native Vircon32 sibling exists — used as a reference

Per explicit instruction, `C:\github\retrotime_vircon32` — a real, previously
published NATIVE Vircon32 port of this exact game, by the same upstream
author (joyrider3774), built directly against `video.h`/`audio.h`/`input.h`
instead of a Playdate-API shim — was read and used as a structural reference
before writing this port, the same relationship `sokoban_vircon32` has to
`games/sokoban`. It settled two of this port's biggest architectural
questions before any code was written:

1. **The sprite-sheet cropping redesign.** Upstream's `CImage`/`CSprites`
   crop animation frames out of a shared strip PNG via `SrcRect` (pixel
   rectangles) at draw time. This shim's `drawBitmap`, for a ROM-texture
   bitmap, only bounding-box-*tests* a clip rect before issuing one
   unclipped GPU blit of the bitmap's full extent (the same limitation
   already found and fixed once per sprite-strip image in
   `games/rubido`/`games/sokoban`/`games/znax`) — patching that class of bug
   dozens of times over (this game has ~35 distinct sprite sheets) would
   have been the single largest risk in this port. `retrotime_vircon32`
   had *already* solved the identical problem the same way this project's
   established pattern would: registering every sprite sheet as a real
   texture-region table and drawing by flat FRAME INDEX instead of by pixel
   rectangle. This port's own `CImage`/`CSprites` redesign
   (`src/CImage.c`/`src/CSprites.c`, see their own header comments) is a
   direct structural match to `retrotime_vircon32`'s own `CImage_
   DrawImageFuzeTex(Texture*, int AnimTile, ...)` — confirmed independently
   correct, not guessed at.
2. **Dropping the desktop-only "pre-scaled bitmap" cache.** Upstream's own
   `CImage_LoadScaledImage`/`ScaledImages`/`loadDumpedScaledBitmaps` exists
   only because SDL2/desktop blitting has no free hardware scale.
   `retrotime_vircon32` never had this system at all — its own `CImage`
   just scales/rotates at draw time via `set_drawing_scale`/
   `draw_region_zoomed_at`, since Vircon32's GPU does that for free. This
   port does the same (`drawScaledBitmap`/`drawRotatedBitmap`), confirmed
   by a real prior implementation rather than assumed.
3. **The alpha cross-fade transition is gone.** Upstream's `CGame_StartFade`/
   `CGame_StartCrossFade` capture a screenshot into an offscreen bitmap and
   composite a dithered `LCDPattern` mask over several frames for a smooth
   state-transition fade. `retrotime_vircon32`'s own `CGame_StartFade` is a
   literal no-op and `CGame_StartCrossFade` just changes state immediately —
   the native author already made this call. This port follows the same
   precedent (`CGame_StartFade`/`CGame_StartCrossFade` are real functions,
   kept so every call site compiles unchanged, but the fade itself doesn't
   happen) rather than fighting this shim's own real, separate limitation
   here: `pushContext`+`drawBitmap`-of-`getDisplayBufferBitmap()` (upstream's
   own screenshot-capture step) is a documented no-op on this shim for a
   ROM-texture target, so the naive port wouldn't have worked anyway.

Everything else — the actual 8 games' gameplay logic, `CGameBase`'s pause
menu, the whole `CGame` state machine, `TitleScreen`/`Intro`/
`SubScoreScreen`'s UI flow — was ported from the real, unmodified
**retrotime_playdate** source (the actual target of this task), not from the
native sibling; the sibling was consulted only for the three architectural
questions above where it had already independently solved the exact same
platform-mismatch problems this shim has.

## Real dialect findings this session

- **`f`/`F` float-literal suffixes are rejected outright** (`"bad floating
  point literal"`) — confirmed with a minimal one-line repro
  (`float x = 2.5f;` fails to compile). This game's upstream source uses `f`
  suffixes on nearly every float constant (`2.5f`, `0.75f*yscale`, ...) —
  fixed with one project-wide regex pass stripping the trailing `f`/`F` from
  every numeric literal across all 20+ source files (`(\d+\.\d*|\.\d+|\d+)
  [fF]\b` -> the number without the suffix), not by hand-editing each one.
  Not previously documented in this project's own dialect notes — every
  earlier port either avoided the suffix or didn't happen to use enough
  float literals to trip over it.
- **`pi` is a `math.h` macro, silently expanding to `3.1415926...` wherever
  used as an identifier** — already documented in CLAUDE.md/
  VIRCON32_C_DIALECT.md from earlier ports, but this one hit it in a NEW
  place: `CSprites_quickSort`'s partition-index local variable, named `pi`
  in the original upstream-derived code, produced `"expected identifier"`
  pointing at a *use* site instead of the definition, since the compiler
  had already macro-expanded the declaration itself into `int 3.1415926 =
  ...`. Renamed to `pidx`.
- **A registered custom font always draws its own baked ink color,
  regardless of requested draw mode** — the same limitation already
  documented from `games/worm`'s/`games/playing-with-blocks`' own ports,
  hit here for the first time as a genuinely confusing "the whole game
  looks frozen" symptom (see the debugging section below) rather than an
  obviously-wrong color. The real bundled Roboto-Regular `.fnt`/`-table-
  WxH.png` assets (from `Playdate_Api_SDL2`'s own `Source_retrotime/fonts/`
  reference copy) are baked BLACK ink on transparent, matching real
  Playdate's own default black-on-white convention — this shim's custom-font
  draw path doesn't force any tint (draws the region's literal stored
  color, correctly, for fonts that legitimately want non-white ink), so
  black-ink glyphs on this game's black backgrounds rendered completely
  invisible. Fixed by recoloring all 7 baked glyph-atlas PNGs from black to
  white ink at bake time (`tools/gen_font_data.py` crops the tables;
  the recolor step needed adding — see that script and the assets
  themselves), the same fix `games/worm` already used for its own font for
  the identical reason.

## A real debugging detour: "the game is hung" turned out to be "the text is invisible"

The single biggest time sink this session was a false hang diagnosis, worth
recording in full since it's a real, repeatable trap on this platform.

**Symptom**: after Intro completed, the title screen showed its decorative
frame border but zero menu text, and stayed pixel-identical across
screenshots taken 16s, 40s, and 90s apart — matching this project's own
documented "silent infinite loop, no error screen" hang signature exactly
(CLAUDE.md's `pd_impl_text_layout` entry from session 4 describes the same
class of symptom). Chased it hard: disabled all 7 custom font registrations
(no change — same frozen-looking frame), then bisected `TitleScreen_
DrawMainMenu()` by interleaving small `drawRect` markers between every
statement in its menu loop.

**The markers revealed the truth**: every single marker rendered, including
one placed *after* the entire function body. A follow-up test with a
`pd->system->getCurrentTimeMilliseconds()`-driven moving square (drawn
alongside the markers) visibly moved between two screenshots taken 10s
apart — conclusive proof the update loop was running completely normally
the whole time. **There was never a hang at all.** The screen looked frozen
because (a) no button was being pressed so the menu selection genuinely
never changed frame-to-frame, and (b) the menu text was rendering every
frame but was invisible (black-on-black, see the font finding above) — two
independently-boring facts that, combined, look *exactly* like a stuck
program from the outside. Confirmed by recoloring the fonts: the exact same
"stuck-looking" build immediately showed correctly animating, fully
interactive menus and gameplay with no other change.

**Worth remembering generally**: this project's own established "suspect a
hung loop when a screenshot shows no change" heuristic (CLAUDE.md, session
4) is usually right, but isn't sufficient on its own to *confirm* a hang —
only to raise the suspicion. A cheap, decisive test (drawing something whose
value changes over real time, like a clock-driven marker) is the fast way to
tell "genuinely frozen" apart from "running fine, nothing visible is
changing" *before* spending time chasing an infinite loop that was never
there. The debug markers/moving-square technique used here is a direct
descendant of `games/kaesugaesu`'s own "on-screen fillRect counter bar,
console logging doesn't reach the browser" lesson — same tool, applied to
disprove a hang instead of proving a redraw was happening.

## Two small, deliberate real-bug fixes found while porting

1. **`CGameFrog_Draw` drew sprites BEFORE the background, upstream.** Every
   other one of the 8 games draws its background first, then its sprites —
   `CGameFrog.c`'s own `Draw` function had the two calls in the opposite
   order, meaning the opaque full-screen background image would always
   paint over the frog/traffic/water sprites drawn immediately before it,
   hiding them completely. Fixed by swapping the two calls to match every
   sibling game (see `CGameFrog.c`'s own header comment).
2. **Block Stacker's hard-drop (B button) never actually did anything on
   real Playdate hardware.** Upstream's own `CInput.c` only ever sets
   `CInput_Buttons.ButBack` from `kButtonB` (used for the pause menu/back
   navigation), never a separate `ButB` field — but `CGameBlockStacker.c`
   reads `CInput_Buttons.ButB` directly for its hard-drop control, and the
   game's own in-game help text documents "(B) for quick drop." This is a
   real, provable upstream bug (confirmed by reading `CInput.c` directly,
   not assumed), not a porting artifact. Fixed in this port's `CInput.c` by
   also setting `ButB` on a B-button press/release, alongside the existing
   `ButBack` — matches the game's own documented control scheme, and
   doesn't affect the pause menu at all since `CGameBase` only ever reads
   `ButBack`, never `ButB`.

## Real bug found and fixed: Toady's water/road/grass lane background

**Symptom** (user-reported): the water/road/grass lane background tiles in
Toady (the Frogger clone) rendered as a garbled/dithered mess bleeding well
off the left of the playfield, with a gap on the right where the decorative
tree-border background (`frog/background.png`) showed through instead of
lane content.

**Root cause**, confirmed against real, unmodified upstream source
(`CGameFrog.c`/`CImage.c`/`CSprites.c`): upstream's own "col == 0 is a hack
to have less drawing calls" trick (its own comment, preserved verbatim in
this port) draws exactly ONE `watergrass.png` cell (448x16 native pixels,
NOT a per-column tile) per row, centered on column 0's own 16px-wide slot
(`CGameFrog_playerspeed` apart from every other column) — not the
playfield's own center. On real hardware this relies on a genuine
destination clip rect (inside `DrawBitmapSrcRec`'s pd_helperfuncs.c
implementation) to reveal only the ~224px window overlapping the 224px-wide
playfield out of that oversized 448px cell. This shim's `drawBitmap` on a
ROM-texture bitmap only ever does a bounding-box REJECT (skip the whole
draw if it can't possibly touch the clip rect), never real per-pixel
clipping (`shim/pd_impl_context.h`) — the same bug class already fixed once
for `games/rubido`'s `peg.png` and `games/sokoban`'s player/box sprites
(search `CLAUDE.md` for "DrawBitmapSrcRec"), except here the needed fix is a
genuinely SMALLER sub-rectangle within an oversized cell, not a different
whole-cell frame index. Worked out the exact math: with
`CGameFrog_playerspeed` = 16 Playdate-logical pixels, `numcols` = 14,
`playfieldwidth` = 224, `screenleft` = 88, column 0's slot centers the
448-wide cell at destination x = [-128, 320) against a playfield of
[88, 312) — ~88px of real, visible bleed into the left margin, ~8px of
overflow on the right (asymmetric, because column 0's slot is nowhere near
the playfield's own center).

**Fix**, the same established shape as the rubido/sokoban DrawBitmapSrcRec
fixes — bake real, pre-cropped GPU regions at build time instead of
relying on runtime cropping/clipping:

1. `tools/repack_spritesheets.py` gained `repack_watergrass_band()`: crops
   EVERY one of `watergrass.png`'s 15 native frames (not just the ones the
   game uses, so `tilenr` numbering stays unchanged) to exactly the
   224px-wide destination window real clipping would have left visible
   (source x = [216, 440) of the native 448px cell — the exact derivation
   above, computed once and hard-coded since it depends only on constants
   that don't change at runtime), then repacks them into a denser 3x5 grid
   (672x80 total) instead of native 5x3 (which would be 1120px wide at this
   crop size — over Vircon32's 1024px texture limit).
2. `vircon_assets.c`'s `registerBitmapTable` call for `graphics/frog/watergrass`
   changed from `(columns=2, rows=8, cellW=448, cellH=16)` to
   `(columns=3, rows=5, cellW=224, cellH=16)` — same asset path, same 15
   logical frame indices, just correctly-sized cells.
3. `CGameFrog_createobject`'s water/road/grass branch: since the new cell's
   224px width exactly equals `playfieldwidth`, drawing it CENTERED ON THE
   PLAYFIELD'S OWN CENTER (`screenleft + playfieldwidth/2`) instead of
   column 0's own off-center slot lands it pixel-exact on
   `[screenleft, screenright)` with no clipping needed at all. Only the
   DRAW position (`object->spr->x`) changes — `object->pos.x` itself (and
   every other column's own invisible object) is untouched, so collision
   math still sees the exact same per-column boxes it always did.
4. **A second real bug, found visually after the first attempt looked
   right in isolation but wrong on screen**: `CGameFrog_updateobjects`
   unconditionally re-syncs every alive object's `spr->x` from `pos.x`
   EVERY FRAME (`GameFrog->objects[i].spr->x = (float)(int)GameFrog->objects[i].pos.x;`)
   — which silently snapped the one-time creation-time recenter above
   straight back to column 0's own slot the very next frame, before it was
   ever actually drawn. The first rebuild showed the correctly-SIZED band
   (224px wide, matching the new registration) still sitting at the WRONG
   position (bleeding left, gap on right) — same shape of symptom as the
   original bug, just smaller in magnitude, which made it obvious this
   was a second, distinct issue rather than the first fix simply not
   having worked. Fixed with a new field, `CSpriteObject.bgBandVisible`
   (not in upstream — see `CSpriteObject.h`'s own header comment), set
   once at creation for the one visible per-row object and checked every
   frame in `CGameFrog_updateobjects` to re-apply the recenter right after
   the resync that would otherwise undo it.

**Verified visually** via the WebEmulator+Puppeteer workflow, at the pixel
level: cropped narrow strips straddling the exact expected boundaries
(`screenleft`+letterbox-offset = physical x=208, `screenright`+offset=432)
show a crisp, exact transition between the lane band's fine regular dither
pattern and the tree-border image's blobbier organic dither, right at the
predicted pixel column, on all four visible lanes simultaneously and after
scrolling — no bleed past the left edge, no gap on the right. Gameplay
(moving up a row, scored +20) confirmed the fix didn't disturb collision.

## Real shim bug found and fixed: Brick Breaker's block death-spin swung/orbited instead of spinning in place

User report: when a block is destroyed, `CGameBreakOut.c`'s death animation
(`CSprites_SetSpriteRotation( GameBreakOut->blocks[idx].spr, 720 * funcval )`
— a 720-degree spin combined with a diagonal drift and a fade) visibly
swung/orbited the block around a point that wasn't its own center, instead
of spinning cleanly in place. This was a real, general `shim/
pd_impl_bitmap.h` bug, not specific to this game or this animation — it
just happened to be the first place in this whole project's ~20-game
catalog where a *rotated* bitmap frame with a nonzero texture-space
position (i.e. any frame past the first in an `LCDBitmapTable`, which is
exactly what `Spr->animTile` selects for a block) got exercised through
`pd->graphics->drawRotatedBitmap`.

**Root cause**: Vircon32's `set_region_hotspot()` (`video.h`) is NOT a
0-based offset within a region — it's an ABSOLUTE texture-space coordinate,
the same coordinate space as the region's own `min_x`/`min_y` (confirmed
directly from `video.h`'s own `define_region_topleft`/`define_region_center`,
which pass `min_x`/`(min_x+max_x)/2` straight through as the hotspot, and
independently from the WebEmulator's own GPU emulation source,
`V32GPU.cpp`'s `DrawRegion()`: `RelativeMinX = Region.MinX - Region.HotspotX`).
`pd_impl_gfx_drawRotatedBitmap` computed the rotation hotspot as
`bitmap->width * centerx` alone — a region-RELATIVE 0..width offset — which
only ever produced the CORRECT absolute coordinate for a region whose own
`minX`/`minY` happens to be 0 (frame 0 of any strip/table, or any single
`registerBitmap()` asset at the texture's origin). For any other frame
(nonzero `minX`, e.g. frame index 1-5 of the `breakout/blocks` 6-frame
table this game's blocks use), the extra `(Region.MinX, Region.MinY)`
offset baked into the resulting quad coordinates gets ROTATED right along
with the bitmap as the angle animates — producing exactly a
swinging/orbiting visual instead of an in-place spin. A second, more
insidious bug rode along with it: the function "restored" the hotspot to
literal `(0,0)` after drawing, when the region's own correct resting
hotspot (matching how it was registered via `define_region_topleft`/
`define_region_matrix`) is `(minX, minY)` — so a SINGLE `drawRotatedBitmap`
call on a non-origin region used to permanently corrupt that region's
hotspot for every LATER plain `drawBitmap`/`drawScaledBitmap` call too,
since nothing else ever redefines a region's hotspot after startup
registration.

**Confirmed in isolation before touching any game code**, per this
project's own established convention: `probes/p25_rotatedbitmap_pivot/`
(kept as a permanent regression probe) registers a 2-frame bitmap table
(frame 0 at texture minX=0, frame 1 at minX=32 — the exact condition that
distinguishes the bug from "looks correct") with an asymmetric marker
(a black square in one quadrant, a red dot at the true center) and draws
both frames at 0°/45°/90°/180°, each on top of a fixed on-screen crosshair.
Pre-fix, frame 0 (minX=0) stayed correctly pinned to the crosshair at every
angle — the exact reason this bug was invisible in every prior probe/game —
while frame 1 (minX=32) visibly swung to a different offset from the
crosshair at every angle, an unambiguous single-screenshot reproduction.
Post-fix, both rows are pixel-identical: correctly centered on the
crosshair at all four angles. See the probe's own `p25_before_fix_bug_
confirmed.png` / `p25_after_fix_confirmed.png`.

**Fix** (`shim/pd_impl_bitmap.h`): `LCDBitmap` gained real `minX`/`minY`
fields (the region's own absolute texture-space top-left, tracked all the
way through `registerBitmap`/`registerBitmapTable`/`loadBitmap`/
`loadIntoBitmap`/`copyBitmap`/`loadBitmapTable`/`loadIntoBitmapTable`/
`getTableBitmap`'s per-frame cache-build path — the latter now derives each
individual frame's own `minX`/`minY` from the table's grid shape, since a
table's own `columns` had to be tracked for the first time too).
`drawRotatedBitmap` now computes the hotspot as `bitmap->minX +
width*centerx` (not `width*centerx` alone) and restores it to
`(bitmap->minX, bitmap->minY)` afterward (not literal `(0,0)`).

**Verified against real gameplay, not just the probe**: rebuilt
`bin/retrotime.v32`, navigated Title -> Start Game -> Lives Mode -> Brick
Breaker via the WebEmulator+Puppeteer workflow (a private, session-local
serving directory — see the shared-`WebBuild/`-race hazard documented
elsewhere in this project's `CLAUDE.md`), and captured the paddle bouncing
the ball into the block wall. The captured death-spin frames show the
debris drifting smoothly along a single diagonal path while spinning, not
jumping between unrelated screen positions — confirmed correct by the user
directly against the rebuilt ROM.

**A related sibling bug found and fixed in the same investigation, in a
DIFFERENT game**: the coordinator asked whether `games/kaesugaesu`'s
title-screen logo pop-in animation (reported by the user as also looking
"a bit off") shared this same root cause. It does not — grepping
`games/kaesugaesu/src/` for `drawRotatedBitmap`/rotation of any kind found
zero call sites, so the hotspot bug above literally cannot reach it. But
investigating anyway (rather than dismissing on the grep alone) found a
real, separate bug in the SAME family: `games/kaesugaesu/src/Game/Game.c`'s
`draw_title()` animates each logo letter's pop-in via
`pd->graphics->drawScaledBitmap(..., cos(t*pi/10), 1.0)` (or the transposed
Y-scale form) — and `cos()` genuinely goes negative for part of every
letter's animation cycle. `pd_impl_gfx_drawScaledBitmap` had no negative-
scale position compensation at all, unlike its sibling `drawBitmap` (whose
own comment already explains why one is needed: "a negative scale flips
AWAY from the hotspot, so without this the bounding box would shift instead
of staying anchored at (x,y)") — so the instant a letter's scale crossed
zero, its rendered position jumped from one side of its anchor point to the
completely other side, visible as exactly the reported "swings/drifts"
symptom. Fixed by adding the same kind of compensation `drawBitmap` already
had, generalized for an arbitrary scale magnitude (not just `|scale|==1`):
`shim/pd_impl_bitmap.h`'s `pd_impl_gfx_drawScaledBitmap` now shifts the
draw position by `width * -xscale` / `height * -yscale` whenever the
corresponding scale is negative. Rebuilt `bin/kaesugaesu.v32` and confirmed
via the WebEmulator that the animating letter now stays in its correct
horizontal slot throughout the pop-in instead of jumping sides — confirmed
correct by the user directly.

Both fixes are general `shim/` fixes, not specific to either game — full
regression sweep (every game's `main.c` in this project, every bitmap-
touching probe) recompiled clean after both changes.

## Real shim bug found and fixed: music silently never played, for 5 of the 9 tracks

User report, no further detail given: "also music does not seem to work in
retrotime." Investigated fresh rather than assumed to be a recurrence of any
of this project's three previously-fixed music bugs (looping-stops-after-one-
cycle, silently-fails-to-resume-after-a-title-round-trip, or the still-open
rapid-track-switching BIOS-hang fragility) — it turned out to be none of
those, a genuinely new, fourth, distinct bug.

**Reproduced and characterized first**, via a temporary on-screen debug
overlay (`CGame_MainLoop`'s own tail, since `logToConsole` output does not
reach the WebEmulator's browser console — this project's own established
technique, see CLAUDE.md's kaesugaesu debugging entry) showing
`CAudio_IsMusicPlaying()` as a filled/empty square plus
`CAudio_MusicSlotsUsed()/CAudio_MusicSlotsMax()`, `CAudio_GetVolumeMusic()`,
and `CurrentGameMusicID` as text. This immediately showed the real shape of
the bug: on the **Select Game Mode** screen (title music already should have
been loaded+playing since `CGame_Init`), the overlay read `Sl:0/12 ID:-1`
with an empty (not-playing) square — the title track had never loaded at
all. Driving into real gameplay (WebEmulator+Puppeteer, keyboard `x`=Button A
navigating Title → Start → Lives Mode → a chosen game) showed the identical
`Sl:0/12 ID:-1`/not-playing state for **Invaders** and **Snakey**, while
**Block Stacker** showed `Sl:1/12 ID:0`/playing correctly — i.e. some tracks
worked and others didn't, deterministically, by title — not a hang (FPS
stayed pinned at 60 throughout, no frozen frame) and not "stops after N
seconds" (the same tracks that failed showed `Sl:0` from the very first
frame they could have loaded, never transitioning). Sound EFFECTS (menu
navigation blips, in-game shoot/hit sounds) worked normally throughout, in
every game tested — this was music-specific.

**Root cause, confirmed by exact count, not guessed**: `games/retrotime/src/
vircon_assets.c` makes **37** `pd_impl_snd_registerSound()` calls total (28
sound effects + 9 music tracks — already correctly documented in this
README's own "Asset pipeline" section below, written by an earlier session
that had no reason to connect it to a bug). `shim/pd_impl_sound.h`'s
`PD_MAX_SOUND_ASSETS` was **32** — a fixed-size registry
(`SoundAssetEntry[PD_MAX_SOUND_ASSETS] g_pd_soundAssets`) that
`pd_impl_snd_registerSound()` silently stops filling once full
(`if (g_pd_soundAssetCount >= PD_MAX_SOUND_ASSETS) return;` — no error, no
log, no assert of any kind). Since sound effects are registered first in
`vircon_assets.c` and all 28 fit, the OVERFLOW landed entirely on the music
section: only the first 4 music tracks in registration order (blockstacker,
breakout, fasterdave, frog — filling the registry's last 4 of 32 slots)
actually got an entry; the remaining 5 in call order (**invaders, main,
pang, ramit, snakey**) silently never made it into the table. Every later
`pd_impl_snd_findSoundID()` lookup for one of those 5 paths returns -1
forever, so `CAudio_LoadMusic()` returns -1 for those games/the title
screen, and `CAudio_PlayMusic()`'s own `if (MusicID < 0) return;` guard
makes every subsequent play attempt a silent, permanent no-op — indistin-
guishable, from the game's own code, from "this asset genuinely doesn't
exist." This exactly explains the reproduced symptom set: `main` (title)
and `invaders`/`snakey` (2 of the 3 mini-games spot-checked) are 3 of the 5
silently-dropped tracks; `blockstacker` is one of the 4 that fit. No other
game in this project's ~20-game catalog registers anywhere near 32 sounds
(`puzzleland`, the next-largest, registers 15) — that's why this went
uncaught until a game this sound-asset-heavy (by far the largest in this
project) was ported.

**Fix** (`shim/pd_impl_sound.h`, a general shim fix, not retrotime-specific):
`PD_MAX_SOUND_ASSETS` raised from 32 to 64 — real headroom above
retrotime's own 37, not just a bump to 38, so the next sound-heavy game
doesn't silently re-trip the identical trap. The header comment at the
`#define` now spells out the whole silent-overflow failure mode in detail,
so a future "some assets mysteriously don't work, others do" report gets
checked against this cap immediately rather than re-diagnosed from
scratch.

**Verified with the same debug overlay, same reproduction steps, after the
fix**: title screen now shows `Sl:1/12`/playing (`main/music` loaded);
fresh runs of Invaders and Snakey (previously `Sl:0/12`/not-playing) both
now show `Sl:2/12 ID:1`/playing; Block Stacker (previously-working, used as
a control) still shows correctly (`Sl:2/12 ID:1`/playing) — confirming the
fix is additive, not a regression for the tracks that already worked.
Re-checked 8+ seconds into gameplay for both Invaders and Snakey to confirm
the music kept playing rather than starting and immediately stopping (would
have indicated a recurrence of the separate, already-fixed "stops after one
loop" bug) — both still showed the filled/playing square. Debug overlay
removed before the final rebuild; the production `bin/retrotime.v32` was
rebuilt clean and re-screenshotted (title menu + Invaders gameplay) to
confirm no visual regression from the overlay's removal.

**Infrastructure hazard hit and worked around during this investigation,
worth restating**: the shared WebEmulator `WebBuild/` directory (and, this
time, even a per-task "private" scratch serving directory reused from an
earlier, unrelated session) can have MULTIPLE stray `python -m http.server`
processes still bound to the same port from prior work — `netstat` showed
four separate listeners on one chosen port, and curl-fetching the actually-
served bytes (not just checking the file on disk) caught a screenshot
showing an entirely different, unrelated game's intro splash even though
the correct ROM was sitting on disk the whole time. Fixed by killing the
stray listeners and moving to a freshly-confirmed-unused port, then
byte-verifying the SERVED response (not just the file on disk) via `curl`
immediately before and after every Puppeteer run for the rest of the
investigation. Worth remembering alongside this project's existing
shared-`WebBuild/`-race entries: a private-looking scratch directory is not
automatically free of collision risk if the PORT it's served on can still
be shared with old, still-running processes from earlier sessions.

## Real bug found and fixed: Faster Dave's background disappeared during gameplay

User report: "in retrotime's faster dave game the background does not
remain visible it shows very briefly and then while playing goes away."
This was this game's own bug, not a recurrence of anything already fixed
elsewhere in this session (Toady's lane-background clipping and Brick
Breaker's rotation pivot are both unrelated code paths — grepped first to
rule out a shared cause before starting a fresh investigation).

**Reproduced first, characterized before touching any code**: WebEmulator+
Puppeteer, an isolated scratch serving directory (a fresh, never-before-used
port, `md5sum`-verified against the just-built ROM before every screenshot —
this project's own established defense against the shared-`WebBuild`/
stale-listener hazards documented elsewhere in this file). Contrary to the
user's own "shows briefly, then disappears" description, the actual
reproduction showed the background **already fully black from the very
first rendered frame of gameplay** (the Ready/Go countdown screen) through
a full 25-second idle soak — never visible even momentarily. Worth noting
as a real discrepancy from the report, not silently smoothed over: real
hardware or an earlier build may have shown a genuine one-frame flash this
WebEmulator repro didn't catch, but the STAYS-BROKEN part of the report
reproduced solidly and turned out to have a single, complete root cause
that explains full invisibility just as well as a would-be one-frame flash.

**Root-caused via targeted, iterative debug instrumentation** (temporary
`fillRect`/`CFont_WriteText` markers injected directly into
`CGameFastEddy.c`/`CGame.c`, rebuilt and re-screenshotted after each change
— no filesystem access to add a standalone probe target for this one, so
the game binary itself became the diagnostic harness, same technique the
concurrent music-registry investigation above used). Confirmed step by
step: `CGameFastEddy_Draw()` really does run every frame (its early-return
guard never triggers during normal play); the background asset itself
loads correctly (`GameFastEddy->background` = a valid GFXID, its
`LCDBitmapTable` lookup succeeds, `CImage_ImageSize` reports the exact
expected 400x240); the baked ROM texture itself is correct pixel-for-pixel
(decoded back via `vircon2png` and visually confirmed to be the intended
dithered forest/pipe pattern, not garbage). None of the usual suspects
(GFXID collision, asset-registry exhaustion, a `GameState`/`SubGameState`
transition triggering the early return) were the cause — each was checked
directly against real values, not assumed clean.

The actual cause: a debug marker drawn immediately after
`CGameFastEddy_DrawBackground()` but before `CSprites_DrawSprites()`
rendered fine, while the same marker drawn *inside* `DrawBackground()`
right after the real background draw did not — meaning something drawn
during `CSprites_DrawSprites()` was painting over a large fraction of the
screen. Temporarily hiding just the floor-tile sprites (`CSprites_
SetSpriteVisibility(..., false)` in `CGameFastEddy_createfloors`) made the
background reappear in full immediately — isolating the cause to those
sprites specifically, confirmed with a debug print of their actual computed
scale before touching the real fix: **`scale.x` was 125.0**, not the
intended ~1.95.

`CGameFastEddy_createfloors()` computes each floor tile's scale from
`CImage_ImageSize(spritesheet)`, then applies upstream's own `tz.x /= 9 *
4; tz.y /= 10 / 2;` — a conversion that makes sense only if
`CImage_ImageSize()` returns the WHOLE spritesheet's native pixel
dimensions (real Playdate semantics, dividing a full multi-skin sheet down
to one cell). This port's own `CImage_ImageSize()` doesn't work that way —
every registered image here is a real `LCDBitmapTable` (see `CImage.h`'s
own header comment), and `ImageSize` already reports ONE CELL's size
directly (64x64, matching `vircon_assets.c`'s own `registerBitmapTable`
call for this asset). Applying upstream's extra "shrink a whole-sheet size
down to one cell" division on top of an already-per-cell size collapsed
`tz` to `(1, 12)` instead of the real `(64, 64)` (integer division:
`64/36=1`, `64/5=12`), inflating the resulting scale to `125/1 = 125`
instead of the intended `125/64 ≈ 1.95`. Every floor tile — 3 per row × 5
rows — rendered as a roughly 8000px-wide smear (64px native width × 125),
which, layered across all 15 tiles, blanketed nearly the entire visible
screen and hid the correctly-drawn background completely underneath it,
every single frame from the very first one gameplay could render. Grepped
every other `CImage_ImageSize()` call site across all 8 mini-games (`grep
-n "CImage_ImageSize" src/games/*.c`) for the same "extra grid-division
after an already-per-cell lookup" pattern — this was the only one; every
other call site (key/ladder sizing here, and every other game's own
background/paddle/ball/bat sizing) already uses the result directly,
matching this port's actual semantics correctly.

**First fix attempt (incomplete)**: removed the two `tz.x /= 9 * 4; tz.y /=
10 / 2;` lines from `CGameFastEddy_createfloors()` entirely, reasoning that
`CImage_ImageSize` already returns the correct per-cell size this port
needs and no further conversion should be required. This fixed the gross
125x-oversized smear and made the background visible again — but a
follow-up user report ("floors don't reach the edges") caught a real
regression this introduced: with the division simply deleted, `scale.x`
computed to only `~1.95` (down from the broken `125`), sizing each floor
tile to *exactly* its `rowfloorsizex`-wide slot with zero overlap — but
since `numfloortilesperrow` truncates `playfieldwidth / rowfloorsizex`
(`400/125 = 3.2 -> 3`) down to a whole tile count, 3 tiles at exactly
125px each only covers `375` of the `400`px play width, leaving a visible
25px gap at the right edge instead of the intended edge-to-edge floor.

**Second look, comparing against real upstream source
(`CGameFastEddy.c`/`CImage.c`/`CSprites.c` in the real
[retrotime_playdate](https://github.com/joyrider3774/RetroTime) checkout)
to find what the `9*4`/`10/2` division was ACTUALLY meant to produce, not
just to confirm it looked wrong**: on real hardware, `CImage_LoadImage`
loads the WHOLE spritesheet as one `LCDBitmap` (`loadBitmap`, not a table)
and `CImage_ImageSize` returns that whole image's real pixel size —
confirmed the real `fasterdave/floortileset.png` is genuinely **576x640**.
Upstream's `tz.x /= 9*4` (=36) and `tz.y /= 10/2` (=5) reduce that to
`(16, 128)` — and `576/36` and `640/5` both being exact confirms 36 and 5
are the image's own true column/row counts (36 columns x 5 rows), NOT the
9x10 *logical* tile grid `CSprites_SetSpriteImageTiles(sprite,
&spritesheet, 9, 10)` separately crops frames from for animation purposes.
Checking real `CSprites_SetSpriteImageTiles` confirms THAT computation
independently: `tileSizeX = floor(576/9) = 64`, `tileSizeY =
floor(640/10) = 64` — so the actual per-frame CROP size used for drawing
really is 64x64 (matching this port's own `registerBitmapTable(...,9,10,
...,64,64)` registration exactly, confirming that part was always right),
while the SEPARATE `tz` used only for the floor's own SCALE calculation is
a different, smaller `(16,128)` value from the same whole image divided a
different way. The two computations are deliberately different — dividing
the whole sheet down to 16x128 (not the 64x64 crop size) is what makes
each drawn floor tile render much WIDER than its 125px-wide position slot
(`dstW = 64 * (125/16) = 500`), so that 3 heavily-overlapping 500px-wide
tiles comfortably span (and safely overshoot, clipped) the full 400px
width — the real, intended design, not a coincidence.

**Fix, corrected** (`games/retrotime/src/games/CGameFastEddy.c`, still
this game's own bug, not a shim issue): rather than deleting the
conversion, it's reconstructed in terms of THIS port's own
already-per-cell `CImage_ImageSize` result instead of real hardware's
whole-sheet one. Since this port's registered grid is 9 columns x 10 rows
(matching the real `SetSpriteImageTiles(..., 9, 10)` call exactly), whole
width = `cellWidth * 9` and whole height = `cellHeight * 10`, so upstream's
`wholeWidth/(9*4)` reduces algebraically to `cellWidth/4` and
`wholeHeight/(10/2)` reduces to `cellHeight*2` — no need to know the real
whole-sheet size at all. `CGameFastEddy_createfloors()` now does
`CImage_ImageSize(spritesheet, &tz); tz.x /= 4; tz.y *= 2;`, producing the
exact same effective `tz = (16, 128)` real hardware computes, and thus the
same `scale.x ≈ 7.8`/`dstW = 500` per-tile behavior.

**Verified visually, both fixes together**: background stays visible (the
original bug) from the very first Ready/Go frame through a 20+ second
extended play session, AND the floor now visibly spans edge-to-edge across
the full play width with no gap at either side, at every checkpoint
screenshot taken (0.2s, 2s, 6s, 12s, 20s into gameplay) — health dropping
from 3 to 2 across a real enemy collision during that window confirms
genuine ongoing gameplay, not a frozen frame. All temporary debug
instrumentation (fillRect markers, debug globals, on-screen text) removed
before the final rebuild.

## One deliberate, documented simplification (not a bug)

`CGamePang_drawbullet`'s chain-bullet visual uses a screenshot-capture trick
upstream (`pushContext`+`drawBitmap`-of-`getDisplayBufferBitmap()` into a
temp buffer, then redrawing a strip of it back over the bullet's bottom
overflow so the growing "bubble chain" beam looks like it emerges from the
ground instead of the bottom of the screen). `drawBitmap` while a context is
pushed is a documented no-op on this shim for exactly this kind of
composite (see `shim/pd_impl_context.h`'s own header comment). This port
just draws the bullet sprite plainly — a small, purely cosmetic
simplification (no bottom-edge cleanup on the chain beam); collision,
scoring, and timing are all identical to upstream.

## Asset pipeline

- **41 images**, all registered as real `LCDBitmapTable`s (even single-frame
  ones) since this port's `CImage_LoadImage` always does a table lookup by
  frame index — see `src/CImage.h`'s own header comment for the full
  SrcRect -> AnimTile redesign this required.
- **5 sprite sheets needed repacking at build time** before baking, since
  Vircon32's GPU has a hard 1024x1024 max texture dimension and the real
  upstream assets exceed it in at least one axis: `fasterdave/
  Character_character_{climb,run,idle,jump_up}.png` (single-column strips
  up to 270x5265 px) and `frog/watergrass.png` (a native 5x3 grid whose own
  width, 2240px, already exceeds budget). Re-tiled into denser grids
  (`tools/repack_spritesheets.py`, kept for reproducibility) — three
  (climb/idle/run) needed a genuine resolution downscale, since 15-16
  frames at their native ~270x350 cell size exceed 1024x1024's total pixel
  budget at ANY grid arrangement, not just one axis; jump (6 frames) and
  watergrass (a wide-short cell that just needed a 2-wide/8-tall grid
  instead of its cramped native 5x3) fit at full native resolution with no
  quality loss at all.
- **7 real bundled fonts** (Roboto-Regular 11/12/13/16/20/23/26pt), from the
  real `.fnt`/`-table-WxH.png` assets in `Playdate_Api_SDL2`'s own
  `Source_retrotime/fonts/` reference copy — cropped to the first 6 rows (96
  cells >= the 95 printable-ASCII glyphs actually used, matching every
  other font-baking port in this project) and recolored from black to white
  ink (see the dialect findings above) by `tools/gen_font_data.py`.
- **37 sounds** (28 SFX/UI sounds + 9 real music tracks). The music tracks
  are genuinely long, full songs stored as IMA-ADPCM-compressed WAV
  upstream (~2-10MB each compressed) — `wav2vircon` decodes these to raw
  PCM at build time, so the baked `.vsnd` files balloon to 10-40MB each.
  **The resulting ROM is ~207MB** — large, but not a bug: the real,
  already-shipped native `retrotime_vircon32` sibling's own ROM (baking the
  exact same music tracks) is ~222MB, confirming this is the real cost of
  this game's own audio content on this platform, not something specific
  to this port.

## Build

```
cd games/retrotime
Make.bat
```

Produces `bin/retrotime.v32`. Same toolchain/workflow as every other game in
this project (see the root `CLAUDE.md`).
