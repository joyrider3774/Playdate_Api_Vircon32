//
//  draw.c
//
#include "draw.h"
#include "../utils/fonts.h" // for getFullCircle2xFont()
#include "../utils/pd_pointer.h"
#include "../utils/rensutils.h"	  // for lineIntersectsRect(), isPosOnScreen(),
#include "../utils/transitions.h" // for isTransitioning()
#include "levels.h"
#include "progress.h" // For drawing locked levels and attempt counters

int[16] grey20 = {
	0x88, 0x44, 0x22, 0x11, 0x88, 0x44, 0x22, 0x11,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

LCDBitmap* lockImage = NULL;
LCDBitmap* lockSelectedImage = NULL;
LCDBitmap* titleImageLevelSelect = NULL;
bool drawStartTitle_titleDestroyed = false;

void drawLevels(int selected, int offsetX, int offsetY)
{
	// Lines connecting levels
	for (int i = 0; i < getLevelsLen() - 1; i++) {
		int x1 = getLevel(i)->x + offsetX;
		int y1 = getLevel(i)->y + offsetY;
		int x2 = getLevel(i + 1)->x + offsetX;
		int y2 = getLevel(i + 1)->y + offsetY;

		if (lineIntersectsRect(x1, y1, x2, y2, 0, 0, LCD_COLUMNS, LCD_ROWS) || isPosOnScreen(x1, y1) ||
			isPosOnScreen(x2, y2)) {

			LCDColor lineColour;
			if (isLevelUnlocked(i + 1)) {
				lineColour = (LCDColor)1;
			} else {
				lineColour = kColorWhite; // was a grey20 dither pattern - per direct user instruction, everything grey in this port now draws solid white instead (this call site also sidesteps the same drawLine pattern-color bug documented in CLAUDE.md/draw.c's drawTrajectory comment, since this is a width>1 drawLine call too)
			}

			gfx->drawLine(x1, y1, x2, y2, 4, lineColour);
		}
	}

	// Level nodes
	lazyLoadImageAtPath(lockImage, "images/locked.png");
	lazyLoadImageAtPath(lockSelectedImage, "images/locked_selected.png");

	for (int i = 0; i < getLevelsLen(); i++) {
		int stroke = 4;
		int radius = 22;

		if (i == selected) {
			stroke = 6;
			// isTransitioning returns true when a transition is beginning to play
			if (isTransitioning()) {
				radius = 27;
			} else {
				radius = 30;
			}
		}

		int diameter = radius * 2;

		LCDColor lineColour;
		if (isLevelUnlocked(i)) {
			lineColour = (LCDColor)1;
		} else {
			lineColour = kColorWhite; // was a grey20 dither pattern - per direct user instruction, everything grey in this port now draws solid white instead
		}

		gfx->fillEllipse(getLevel(i)->x - radius + offsetX, getLevel(i)->y - radius + offsetY, diameter, diameter, 0, 0,
						  0);
		gfx->drawEllipse(getLevel(i)->x - radius + offsetX, getLevel(i)->y - radius + offsetY, diameter, diameter,
						  stroke, 0, 0, lineColour);

		if (!isLevelUnlocked(i)) {
			if (i == selected) {
				gfx->drawBitmap(lockSelectedImage, getLevel(i)->x - 32 + offsetX, getLevel(i)->y - 32 + offsetY,
								 kBitmapUnflipped);
			} else {
				gfx->drawBitmap(lockImage, getLevel(i)->x - 24 + offsetX, getLevel(i)->y - 24 + offsetY,
								 kBitmapUnflipped);
			}
		}
	}
}

void drawTextBox(int* text, float percentageTextVisible, int offsetX, int offsetY)
{
	int textLen = (percentageTextVisible * strlen(text)) + 1;

	// upstream: `gfx->getTextWidth(NULL, text, textLen, kASCIIEncoding, 0)` -
	// on real Playdate hardware a NULL font argument means "use the
	// CURRENTLY SET font" (drawLevelText already called
	// gfx->setFont(getFullCircle2xFont()) right before this runs). This
	// shim's getTextWidth originally did NOT implement that fallback -
	// passing NULL used the BIOS font's fixed narrow character width
	// instead, far narrower than this custom font's real ~18-24px glyphs,
	// undersizing the box below. Passing the font explicitly (as done
	// here) sidesteps that. That gap has SINCE been fixed at the shim
	// level too (pd_impl_gfx_getTextWidth now honors NULL correctly), so
	// this explicit-font workaround is no longer strictly required - kept
	// anyway since it's harmless and self-documenting either way.
	//
	// REAL BUG #2, found separately via a direct user report ("draws the
	// boxes too long"): `textLen` above (upstream's own formula,
	// unmodified) reads ONE BYTE PAST the real string at full reveal -
	// landing on its own NUL terminator. This shim's getTextWidth/
	// drawText used to treat that stray NUL as an unregistered-but-real
	// character, advancing a FULL glyph-cell width for it - inflating
	// this box by one whole cell of blank trailing space every time,
	// regardless of what text/font was involved. Real Playdate hardware
	// apparently absorbs this harmlessly; fixed at the shim level
	// (shim/pd_impl_text.h - both pd_impl_gfx_getTextWidth and
	// pd_impl_text_printLenCustom now treat an embedded NUL as a real
	// terminator, zero advance) since this is a general gap any game
	// reading one byte past its own string could hit, not specific to
	// this call site.
	int textLenPixels = gfx->getTextWidth(getFullCircle2xFont(), text, textLen, kASCIIEncoding, 0);

	if (offsetY < 15) return;
	// Draw text over a white rect for readability
	gfx->fillRect(offsetX - textLenPixels / 2 - 4, offsetY - 39, textLenPixels + 4, 26, 1);
	gfx->drawText(text, textLen, kASCIIEncoding, offsetX - textLenPixels / 2 - 1, offsetY - 40);
}

void drawLevelTitle(int selected, float percentageTextVisible, int offsetX, int offsetY)
{
	if (!isLevelUnlocked(selected)) {
		drawTextBox("...", percentageTextVisible, getLevel(selected)->x + offsetX, getLevel(selected)->y + offsetY - 25);
		return;
	}

	// upstream derives the level's display name at runtime by cutting the
	// "levels/" prefix and ".obl" suffix off the level's own file path -
	// this port has real level NAMES baked at build time instead (no more
	// runtime file path at all - see tools/gen_levels.py), so this is a
	// direct lookup now.
	drawTextBox(getLevelName(selected), percentageTextVisible, getLevel(selected)->x + offsetX,
				getLevel(selected)->y + offsetY - 25);
}

void drawLevelAttempts(int selected, float percentageTextVisible, int offsetX, int offsetY)
{
	offsetY += 78;

	int attempts = getLevelAttempts(selected);
	int[32] text;
	if (attempts == 1) {
		strcpy(text, "1 attempt");
	} else {
		int[16] num;
		itoa(attempts, num, 10);
		strcpy(text, num);
		strcat(text, " attempts");
	}

	drawTextBox(text, percentageTextVisible, getLevel(selected)->x + offsetX, getLevel(selected)->y + offsetY);
}

void drawLevelText(int selected, float percentageTextVisible, int offsetX, int offsetY)
{
	gfx->setFont(getFullCircle2xFont());
	drawLevelTitle(selected, percentageTextVisible, offsetX, offsetY);
	if (isLevelUnlocked(selected)) {
		drawLevelAttempts(selected, percentageTextVisible, offsetX, offsetY);
	}
}

void drawStartTitle(int offsetX, int offsetY, bool destroyTitle)
{
	int posX = offsetX / 4 - 500;
	int posY = offsetX / 4 - 500;
	if (drawStartTitle_titleDestroyed) return;

	lazyLoadImageAtPath(titleImageLevelSelect, "images/title");
	gfx->drawBitmap(titleImageLevelSelect, posX + 65, posY + 75, kBitmapUnflipped);

	// destroy title and prevent this procedure from running again
	if (destroyTitle) {
		gfx->freeBitmap(titleImageLevelSelect);
		titleImageLevelSelect = NULL;
		drawStartTitle_titleDestroyed = true;
	}

	gfx->setFont(getFullCircle2xFont());
	int[8] playStr;
	playStr[0] = ICON_POUND_STR[0];
	playStr[1] = ' ';
	playStr[2] = 'P';
	playStr[3] = 'l';
	playStr[4] = 'a';
	playStr[5] = 'y';
	playStr[6] = 0;

	// upstream draws this via `kDrawModeInverted` (white text over the dark
	// starfield background) - this shim's setDrawMode has no real effect on
	// TEXT (a registered custom font always draws its own baked ink color
	// regardless of requested draw mode, a documented limitation hit
	// repeatedly across this project's ports - games/playing-with-blocks,
	// games/pdxlander, games/puzzleland). Confirmed directly here too
	// (bisected via a throwaway on-screen test build, not by inspection
	// alone): most of this font's glyphs (e.g. the letters) are baked as
	// solid BLACK ink on transparent, which is invisible against this
	// screen's black starfield background with no tint applied. Fixed the
	// same way those other ports fixed the identical problem - a white
	// background box behind the text, sized from the real
	// getTextWidth/getFontHeight, instead of relying on kDrawModeInverted.
	int textW = gfx->getTextWidth(getFullCircle2xFont(), playStr, 6, kASCIIEncoding, 0);
	int textH = gfx->getFontHeight(getFullCircle2xFont());
	gfx->fillRect(posX + 150 - 2, posY + 170 - 2, textW + 4, textH + 4, kColorWhite);
	gfx->drawText(playStr, 6, kASCIIEncoding, posX + 150, posY + 170);
}
