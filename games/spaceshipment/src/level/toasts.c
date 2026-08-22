//
// toasts.c
//
#include "toasts.h"
#include "../utils/fonts.h"
#include "../utils/pd_pointer.h"
#include "../utils/rensutils.h"

#define ANIMATE_IN_TIME 70
#define ANIMATE_OUT_TIME 70
#define LINES_VSPACING 16

// upstream: `LCDOpaquePattern(0b01000100, 0b00000000, 0b00010001, 0b00000000, ...)`
// - see utils/transitions.c's own note on why this is hex, not binary.
int[16] grey105 = {
	0x44, 0x00, 0x11, 0x00, 0x44, 0x00, 0x11, 0x00,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

// When `framesSinceSpawned == -1`, no animation should play
int framesSinceSpawned = -1;

// REAL BUG FOUND #1 (native emulator: "ERROR: INVALID MEMORY WRITE" on
// entering the very first level; root-caused via `-g program` debug
// symbols into misc.h's free(), then by bisection - see this game's
// README for the full trace): upstream declares `static LCDBitmap
// *toastImage;` with no initializer, relying on real C's guarantee that
// statics/globals are zero-initialized. This dialect does not reliably
// provide that guarantee (games/pdxlander's README documents the same
// lesson for a different game) - `toastImage` held genuine GARBAGE at
// startup, and checkForToasts()'s first-ever call (which happens exactly
// on entering level 1, the first level with a toast message) did
// `gfx->freeBitmap(toastImage)` on that garbage pointer, which crashed.
//
// REAL BUG FOUND #2, found immediately after fixing #1 (visual, not a
// crash): upstream pre-renders the whole toast box (background pattern +
// border + all 3 text lines) into ONE offscreen LCDBitmap via
// pushContext(), then just drawBitmap()s the finished result every frame
// at an animated Y position. This shim's pushContext software target does
// NOT support drawText/drawTextInRect at all (a documented, deliberate
// safe no-op - shim/pd_impl_context.h) and does NOT support a PATTERN as
// newBitmap()'s initial fill color (silently falls back to solid white -
// shim/pd_impl_bitmap.h only special-cases kColorBlack/kColorXOR) - so the
// pre-rendered toast came out as a blank white box with no border and no
// text at all. Redesigned to draw the box/border/text DIRECTLY to the
// screen every active frame at the current animated position instead of
// pre-compositing into an offscreen bitmap - every piece this now uses
// (fillRect/drawRect with a real LCDPattern, plain drawText) is fully
// supported on the live-screen (non-pushed) path.
int[3][80] toastLineBuf;
bool[3] toastLineUsed;
int toastImageWidth, toastImageHeight;
int toastImageOffsetX, toastImageOffsetY;
int toastLifetime;

void setToastLines(int* line0, int* line1, int* line2)
{
	int*[3] lines = {line0, line1, line2};

	toastImageWidth = 0;
	toastImageHeight = 6;
	for (int i = 0; i < 3; i++) {
		if (lines[i] == NULL) {
			toastLineUsed[i] = false;
			continue;
		}
		toastLineUsed[i] = true;
		strcpy(toastLineBuf[i], lines[i]);

		int w = gfx->getTextWidth(getFullCircleFont(), lines[i], strlen(lines[i]), kASCIIEncoding, 0);
		if (w > toastImageWidth) toastImageWidth = w;
		toastImageHeight += LINES_VSPACING;
	}
	toastImageWidth += 10;

	// Toast offset to align it to the bottom, centered horizontally
	toastImageOffsetX = (LCD_COLUMNS - toastImageWidth) / 2;
	toastImageOffsetY = LINES_VSPACING * 2 + 23 - toastImageHeight;
}

void checkForToasts(int selectedLevel, int levelAttempts)
{
	if (levelAttempts > 0) return;
	framesSinceSpawned = 0;

	int[80] line0;
	int[80] line2;

	if (selectedLevel == 0) { // First level
		strcpy(line0, "Aim with the crank, then press ");
		strcat(line0, ICON_A_STR);
		strcpy(line2, "Then press ");
		strcat(line2, ICON_A_STR);
		strcat(line2, " to launch!");
		setToastLines(line0, "Use the crank to change launch strength", line2);
		toastLifetime = 400;
	} else if (selectedLevel == 3) { // Restricted
		setToastLines("Walls are impenetrable", "Hitting them means instant death", NULL);
		toastLifetime = 200;
	} else if (selectedLevel == 5) { // Precise Landing
		setToastLines("You can use the D-Pad to fine-tune your aim", NULL, NULL);
		toastLifetime = 200;
	} else if (selectedLevel == 11) { // Antiplanet
		setToastLines("Antiplanets have a negative gravitational pull",
					   "Instead of pulling you towards them, they", "push you away");
		toastLifetime = 300;
	} else if (selectedLevel == 29) { // Kisser
		setToastLines("i'm sorry", NULL, NULL);
		toastLifetime = 130;
	} else {
		framesSinceSpawned = -1;
	}
}

void drawCurrentToast(void)
{
	if (framesSinceSpawned < 0 || framesSinceSpawned >= toastLifetime) return;
	framesSinceSpawned += 1;

	// Toast fly-in/fly-out animation
	int toastHeight = 178 + toastImageOffsetY;
	if (framesSinceSpawned < ANIMATE_IN_TIME) {
		float c = 1.70158;

		float a = 1 + (c + 1) * pow(((float)framesSinceSpawned / ANIMATE_IN_TIME) - 1, 3) +
				  c * pow(((float)framesSinceSpawned / ANIMATE_IN_TIME) - 1, 2);

		toastHeight = (1 - a) * LCD_ROWS + a * toastHeight;
	} else if (framesSinceSpawned > toastLifetime - ANIMATE_OUT_TIME) {
		float a = pow((float)(framesSinceSpawned - toastLifetime + ANIMATE_OUT_TIME) / ANIMATE_OUT_TIME, 3);

		toastHeight = toastHeight - a * LCD_ROWS;
	}

	int boxX = 5 + toastImageOffsetX;
	int boxY = toastHeight;

	gfx->fillRect(boxX, boxY, toastImageWidth, toastImageHeight, kColorWhite); // was a grey105 dither pattern - per direct user instruction, everything grey in this port now draws solid white instead
	gfx->drawRect(boxX, boxY, toastImageWidth, toastImageHeight, 1);
	gfx->drawRect(boxX + 1, boxY + 1, toastImageWidth - 2, toastImageHeight - 2, 1);

	gfx->setFont(getFullCircleFont());
	for (int i = 0; i < 3; i++) {
		if (!toastLineUsed[i]) continue;
		gfx->drawText(toastLineBuf[i], strlen(toastLineBuf[i]), kASCIIEncoding, boxX + 4, boxY + 3 + i * LINES_VSPACING);
	}
}

void removeCurrentToast(void) { framesSinceSpawned = toastLifetime; }
