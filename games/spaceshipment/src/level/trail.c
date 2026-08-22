//
// trail.c
//
#include "trail.h"
#include "../utils/pd_pointer.h"
#include "../utils/rensutils.h" // for PI

// REAL BUG FOUND (visual, not a crash - found by bisection after a "huge
// white box hides the whole level" report): upstream creates the trail
// canvas via `newBitmap(400, 240, kColorClear)`, relying on real Playdate's
// per-pixel ALPHA channel to make undrawn areas genuinely transparent when
// later drawBitmap()'d over the screen. This shim's plain pixel-buffer
// LCDBitmap is strictly 1 bit per pixel (black or white) with NO alpha
// channel at all - shim/pd_impl_bitmap.h's newBitmap() only special-cases
// kColorBlack/kColorXOR, silently treating kColorClear (and everything
// else) as solid WHITE. drawBitmap() then draws that as one big OPAQUE
// 400x240 white rectangle over the entire screen every frame, hiding the
// mothership/planets/target/HUD underneath it completely.
//
// FIRST fix (session 11): gave the trail canvas a real mask
// (setBitmapMask, mask bit 1=visible/0=transparent) instead. That fixed
// the visual bug, but turned out to hide a much bigger REAL PERFORMANCE
// BUG (session 11, follow-up - user-reported "running super slowly",
// profiled via the WebEmulator's F6 CPU/GPU overlay against REAL
// gameplay, not a static screen): `drawTrail()`'s `gfx->drawBitmap()` of
// that 400x240 masked pixel-buffer bitmap pegged the CPU meter at 100%
// EVERY SINGLE FRAME - confirmed via bisection to be the single dominant
// cost in the whole game, well above drawTarget's ellipse arcs or
// drawTrajectory (which, once measured instead of assumed, turned out to
// be minor by comparison - re-enabling just drawTarget barely moved the
// needle, while re-enabling just this trail system alone shot CPU straight
// back to 100%, confirming which of the two originally-flagged leads was
// actually the dominant one). Root cause: `shim/pd_impl_bitmap.h`'s
// `pd_impl_gfx_drawPixelBufferBitmap()` does a real per-pixel CPU-side
// run-length SCAN across the bitmap's full width x height (400x240 =
// 96,000 cells) to find color/mask run boundaries, EVERY frame, regardless
// of how much of the canvas is actually mask-visible - so even a
// freshly-reset, nearly-EMPTY trail (confirmed: the "Aiming" state, which
// never calls addNextTrailPosition() at all, still pegged the CPU at 100%
// with only this system re-enabled) paid the full 96,000-cell scan cost
// every frame, a genuine general shim-level algorithmic issue (a fixed
// O(width*height) cost with no way to skip mostly-transparent regions
// faster) that this game's own design (a full-screen persistent trail
// canvas, standing in for real Playdate's actual persistent screen
// framebuffer, which this shim has no equivalent way to accumulate
// arbitrary vector draws onto for free) triggers on every single frame of
// every single level.
//
// REAL fix: stopped using a full-screen bitmap+mask for the trail
// entirely. The trail is now a plain bounded point LIST (a ring buffer,
// oldest points evicted once full) - `addNextTrailPosition()`/
// `plotTrailX()`/`plotTrailRestart()` just append points (`trailPlot()`),
// and `drawTrail()` draws each one directly to the SCREEN as a real 1x1
// `fillRect()` (its own O(1) solid-color fast path, not the O(width) or
// O(width*height) paths this project has already found and fixed more
// than once elsewhere - see CLAUDE.md's pdxlander/kaesugaesu entries).
// Cost is now proportional to how much trail actually EXISTS (zero for a
// fresh level, small during early flight) instead of a fixed 96,000-cell
// tax paid every frame no matter what - directly fixing the "even Aiming
// is pegged" finding above. `TRAIL_MAX_POINTS` bounds the worst case for
// a very long single flight attempt (older points quietly age out rather
// than the per-frame cost growing without limit) - a real, deliberate,
// documented tradeoff (a very long continuous flight's trail will only
// show its most recent ~40 seconds of history), not a hidden bug.
#define TRAIL_MAX_POINTS 2048
int[TRAIL_MAX_POINTS] trailPointX;
int[TRAIL_MAX_POINTS] trailPointY;
int trailCount = 0;
int trailStart = 0;
int addNextTrailPosition_tick = 0;

void resetTrail(void)
{
	trailCount = 0;
	trailStart = 0;
	addNextTrailPosition_tick = 0;
}

void trailPlot(int x, int y)
{
	int idx = (trailStart + trailCount) % TRAIL_MAX_POINTS;
	trailPointX[idx] = x;
	trailPointY[idx] = y;

	if (trailCount < TRAIL_MAX_POINTS) {
		trailCount += 1;
	} else {
		trailStart = (trailStart + 1) % TRAIL_MAX_POINTS; // ring is full: evict the oldest point
	}
}

// simple Bresenham line, stepping through trailPlot() - upstream's
// drawLine()/drawEllipse() calls here (this function used to run inside a
// pushContext, where both are a documented safe no-op) are gone entirely
// now that trail points draw directly to the screen, but the
// stepped-point shape is kept since it's a fine, cheap way to build a
// multi-point marker out of the same trailPlot() primitive everything
// else here already uses.
void trailPlotLine(int x1, int y1, int x2, int y2)
{
	int dx = abs(x2 - x1);
	int dy = -abs(y2 - y1);
	int sx = 1;
	if (x1 > x2) sx = -1;
	int sy = 1;
	if (y1 > y2) sy = -1;
	int err = dx + dy;

	int x = x1;
	int y = y1;
	while (true) {
		trailPlot(x, y);
		if (x == x2 && y == y2) break;
		int e2 = 2 * err;
		if (e2 >= dy) {
			err += dy;
			x += sx;
		}
		if (e2 <= dx) {
			err += dx;
			y += sy;
		}
	}
}

// Decimated to every 3rd physics-tick call rather than genuinely every
// tick: even with the point-list redesign above (proportional cost, not a
// fixed O(width*height) tax), a SUSTAINED flight still adds one point per
// tick indefinitely, and drawTrail() redraws every accumulated point
// every single frame - real profiling (WebEmulator F6 overlay) showed
// this alone ramping CPU load from ~73% up to ~99% over just 5 seconds of
// continuous flight, even with drawTarget/drawTrajectory both disabled to
// isolate it. A visually continuous-looking trail doesn't need a mark at
// literally every physics tick - decimating to every 3rd call gives
// roughly 3x the flight duration before reaching the same accumulated
// point count/draw cost, the same "reduce total work while keeping the
// same honest visual shape" tradeoff already used for games/pdxlander's
// own EDGE_LENGTH doubling.
void addNextTrailPosition(Vec2F* pos)
{
	addNextTrailPosition_tick += 1;
	if (addNextTrailPosition_tick % 3 != 0) return;
	trailPlot(round(pos->x), round(pos->y));
}

void plotTrailX(Vec2F* pos)
{
	int x = round(pos->x);
	int y = round(pos->y);
	trailPlotLine(x - 8, y - 8, x + 8, y + 8);
	trailPlotLine(x - 8, y + 8, x + 8, y - 8);
}

void plotTrailRestart(Vec2F* pos)
{
	int x = round(pos->x);
	int y = round(pos->y);
	// approximates upstream's partial-arc-plus-arrowhead restart marker
	// with a simple stepped circle outline (16 points) - a faithful-enough
	// substitute for a decorative flourish.
	int segments = 16;
	for (int i = 0; i < segments; i++) {
		float angle = 2.0 * PI * i / segments;
		trailPlot(x + round(8 * cos(angle)), y + round(8 * sin(angle)));
	}
	trailPlotLine(x - 5, y - 6, x - 12, y - 2);
	trailPlotLine(x - 5, y - 6, x - 3, y);
}

void drawTrail(void)
{
	for (int i = 0; i < trailCount; i++) {
		int idx = (trailStart + i) % TRAIL_MAX_POINTS;
		gfx->fillRect(trailPointX[idx], trailPointY[idx], 1, 1, kColorBlack);
	}
}
