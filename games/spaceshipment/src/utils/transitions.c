//
// transitions.c
//
#include "transitions.h"
#include "animation.h"
#include "pd_pointer.h"

// upstream: `LCDOpaquePattern(0b10001000, 0b00000000, 0b00100010, 0b00000000, ...)`
// - binary literals aren't accepted by this dialect's lexer at all
// ("bad floating point literal", confirmed by games/pdxlander's own port),
// so every pattern byte below is hex instead (0b10001000 = 0x88, etc.).
// LCDPattern is `int[16]` here: 8 bitmap bytes + 8 mask bytes (0xFF = fully
// opaque, matching upstream's "Opaque" pattern variant) - see
// shim/pd_impl_context.h's own comment on real LCDPattern support, first
// added for games/pdxlander's identical checkerboard-panel need.
//
// REAL BUG, root-caused (not just observed) via a temporary debug-marker
// build: the ORIGINAL bytes here (0x88/0x00/0x22/0x00 repeating) are a
// sparse ~10%-density dither - only 2 bits set per "on" row, and HALF the
// rows have zero bits set at all. This shim's GPU-path pattern fill
// (`pd_impl_ctx_patternRowMajorityBit`, used by fillRect/hspan/vspan and
// now fillPolygon too) approximates a whole row as whichever bit is more
// COMMON among its 8 pixels - for a density this far under 50%, EVERY row
// majority-votes to black, with no exception. Confirmed empirically (not
// guessed): a debug build proved fillPolygon's scanline loop genuinely
// computes valid spans and issues real draw calls for this pattern - they
// just draw solid black, which is completely invisible against this
// transition's dark space background. Same failure class already
// documented for games/worm's `kColorGrey2` cave walls (CLAUDE.md) - any
// pattern under ~50% density is INVISIBLE via this approximation on a dark
// background, not a bug in the fill code itself, an inherent limit of
// majority-vote-per-row. Fixed by replacing the bytes with a real 50/50
// alternating checkerboard (0xAA/0x55) - `pd_impl_ctx_patternRowMajorityBit`
// breaks an EXACT 4-vs-4 tie by the absolute screen row's own parity (see
// its own comment), so this specific density is the one case guaranteed to
// render as a genuine, visible alternating dither instead of collapsing to
// one flat (and here, invisible) color. Renamed grey50 to match (it's no
// longer really "10% grey" - visually closer to a checkerboard).
int[16] grey50checker = {
	0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

TransitionCallback* callback = NULL;

bool hasCalledTransitionCallback = true;
Animation transitionAnimation = {0.0, 4.5, 0.01};

// Public functions

void transitionTo(TransitionCallback* c)
{
	if (hasCalledTransitionCallback) {
		callback = c;
		hasCalledTransitionCallback = false;
		startAnimation(&transitionAnimation);
	}
}

void drawCurrentTransition(void)
{
	float animationChange = tickAnimation(&transitionAnimation);

	if (animationChange > 0.0) {
		int separationX = LCD_COLUMNS - transitionAnimation.t * LCD_COLUMNS;
		int separationXDelayed = separationX + animationChange * 400;

		// REAL BUG, found+fixed at the shim level (user report: "it seems
		// to be drawn solid white instead of checkered") - fillPolygon
		// never had ANY pattern-color handling at all (not even the
		// majority-vote approximation every other fill primitive already
		// had), silently reinterpreting this pattern's own pointer as a
		// garbage color integer - so this wipe was never rendering the
		// real checkered dither even before the grey->white sweep; that
		// sweep just replaced one wrong-looking result (an undefined
		// tint) with another (solid white). Now that shim/pd_impl_context.h's
		// fillPolygon has real (if approximate) pattern support, matching
		// fillRect/hspan/vspan's own existing fidelity level, the real
		// dither is restored here (see grey50checker's own comment above
		// for why its bytes are a 50/50 checkerboard, not the original
		// sparse grey10 pattern - that sparse density was proven to
		// always render as invisible black-on-black through this shim's
		// GPU-path pattern approximation).
		if (!hasCalledTransitionCallback) { // Fly in
			int[8] coords = {separationX, 0, LCD_COLUMNS, 0, LCD_COLUMNS, LCD_ROWS, separationXDelayed, LCD_ROWS};
			gfx->fillPolygon(4, coords, (LCDColor)&grey50checker[0], kPolygonFillNonZero);

		} else { // Fly out
			int[8] coords = {0, 0, separationX, 0, separationXDelayed, LCD_ROWS, 0, LCD_ROWS};
			gfx->fillPolygon(4, coords, (LCDColor)&grey50checker[0], kPolygonFillNonZero);
		}
		gfx->drawLine(separationX, 0, separationXDelayed, LCD_ROWS, 3, 1);

	} else if (!hasCalledTransitionCallback) { // Halfway point
		startAnimation(&transitionAnimation);
		hasCalledTransitionCallback = true;
		callback();
		gfx->clear(kColorWhite); // was a grey10 dither pattern despite the upstream comment already saying "Fill screen white" - now genuinely white, per direct user instruction
	}
}

bool isTransitioning(void) { return !hasCalledTransitionCallback; }
