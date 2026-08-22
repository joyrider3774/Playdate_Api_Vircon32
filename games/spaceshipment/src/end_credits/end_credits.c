//
// end_credits.c
//

#include "end_credits.h"

#include "../level_select/background.h" // regenerateBackground, drawBackground
#include "../utils/audio.h"		 // playClickSound
#include "../utils/fonts.h"		 // get...Font
#include "../utils/game_state.h"	 // gameState, kStateLevelSelect
#include "../utils/pd_pointer.h"	 // gfx
#include "../utils/rensutils.h"	 // lazyLoadImageAtPath
#include "../utils/transitions.h" // transitionTo

int frame;

void nextFrame(void)
{
	frame++;
	if (frame == 3) {
		frame = 0;
		gameState = kStateLevelSelect;
	}
}

struct TextRow {
	int* c1;
	int* c2;
};

// upstream draws all of this credits-screen text via `kDrawModeInverted`
// (white text over the dark starfield background from drawBackground()) or
// (for the table rows / final icon hint) the plain default mode - neither
// works on this shim: a registered custom font always draws its own baked
// ink color regardless of requested draw mode (a limitation hit repeatedly
// across this project's ports, confirmed directly for this font via
// games/spaceshipment/src/level_select/draw.c's own investigation - most
// glyphs are baked as solid BLACK ink on transparent, invisible against a
// black background with no tint). Fixed the same established way as every
// other port that hit this: a white background box behind each piece of
// text, sized from the real getTextWidth/getFontHeight, instead of relying
// on kDrawModeInverted or assuming the default mode is visible.
void drawTextWithBox(LCDFont* font, int* text, int len, int x, int y)
{
	int textW = gfx->getTextWidth(font, text, len, kASCIIEncoding, 0);
	int textH = gfx->getFontHeight(font);
	gfx->fillRect(x - 2, y - 2, textW + 4, textH + 4, kColorWhite);
	gfx->drawText(text, len, kASCIIEncoding, x, y);
}

void drawTextTable(TextRow* rows, int rowLen, int x, int y, int spacingX, int spacingY)
{
	for (int row = 0; row < rowLen; row++) {
		int rowX = x + row * 2;
		int rowY = y + spacingY * row;
		drawTextWithBox(getFullCircleFont(), rows[row].c1, strlen(rows[row].c1), rowX, rowY);
		drawTextWithBox(getFullCircleFont(), rows[row].c2, strlen(rows[row].c2), rowX + spacingX, rowY);
	}
}

LCDBitmap* titleImageCredits = NULL;

void endCreditsProcess(void)
{
	PDButtons pushed;
	sys->getButtonState(NULL, &pushed, NULL);
	if (pushed & kButtonA) {
		playClickSound();
		transitionTo(&nextFrame);
	}

	drawBackground(0, 0);

	if (frame == 0) {
		lazyLoadImageAtPath(titleImageCredits, "images/title");
		gfx->drawBitmap(titleImageCredits, 70, 90, kBitmapUnflipped);

	} else if (frame == 1) {
		drawTextWithBox(getFullCircle2xFont(), "made by ren", 11, 109, 105);

	} else if (frame == 2) {
		drawTextWithBox(getFullCircle2xFont(), "Special Thanks:", 16, 45, 50);

		TextRow[6] rows = {
			{"SpaceChickn", "Level Design"},
			{"SpaceChickn", "Additional assets"},
			{"toad", "Level Design"},
			{"Deep-fold", "Pixel Planet Generator"},
			{"The community", "for all their support"},
			{"and you!", "for playing"},
		};
		drawTextTable(rows, 6, 45, 80, 150, 17);
	}

	drawTextWithBox(getFullCircleFont(), ICON_A_STR, strlen(ICON_A_STR), 384, 224);
}
