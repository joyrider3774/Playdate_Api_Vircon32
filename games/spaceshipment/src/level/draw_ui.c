//
// draw_ui.c
//
#include "draw_ui.h"
#include "../utils/animation.h"
#include "../utils/fonts.h"
#include "../utils/rensutils.h" // for deg2rad and lazyLoadImageAtPath

// upstream: `LCDOpaquePattern(0b10001000, 0b00000000, 0b00100010, 0b00000000, ...)`
// (named "grey10", but renamed here - utils/transitions.c already has its
// own file-scope "grey10" of the identical pattern, and this dialect has no
// `static` to keep each file's own copy private - a global can only be
// declared once, VIRCON32_C_DIALECT.md section 17.1)
int[16] uiGrey10Pattern = {
	0x88, 0x00, 0x22, 0x00, 0x88, 0x00, 0x22, 0x00,
	0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

bool showHUD = true;

// hoisted from function-local `static` variables (not supported on this
// dialect at all, function-local or file-scope - VIRCON32_C_DIALECT.md's
// cheatsheet) to real globals, one per original call site, keeping
// upstream's exact "runs once, persists across calls" behavior.
int drawAimIndicator_flashing = 0;
Player drawAimIndicator_lastPlayer;

int drawLaunchSequence_framesSinceLaunched = 0;
LCDBitmapTable* drawLaunchSequence_aimModeTable = NULL;

LCDBitmap* restartHintImage = NULL;
LCDBitmap* speedometerImage = NULL;
LCDBitmap* doubleSpeedIndicatorImage = NULL;
LCDBitmap* aimIndicatorImage = NULL;

bool drawHUD_drawOnBottom = true;
Animation drawHUD_hudMoveAnimation = newAnimation(5, 0.01);
int drawHUD_flashing = 0;

Animation drawTitle_heightAnimation = newAnimation(4.5, 0.01);
int drawTitle_framesSinceReached;
LCDBitmap* titleImageUI = NULL;

void drawAimIndicator(int type, Player* player)
{
	// loops from -30 to 30, draw indicators when above 0
	drawAimIndicator_flashing++;
	if (drawAimIndicator_flashing >= 30) drawAimIndicator_flashing = -30;

	// if player != lastPlayer
	if (player->vel.x != drawAimIndicator_lastPlayer.vel.x || player->vel.y != drawAimIndicator_lastPlayer.vel.y) {
		drawAimIndicator_lastPlayer = *player;
		drawAimIndicator_flashing = 0;
	}

	if (type == 0) { // Direction
		if (drawAimIndicator_flashing >= 0) {
			float directionR = atan2(player->vel.y, player->vel.x);

			lazyLoadImageAtPath(aimIndicatorImage, "images/hints/aim_indicator.png");
			gfx->drawRotatedBitmap(aimIndicatorImage, player->pos.x + 16 * cos(directionR),
									player->pos.y + 16 * sin(directionR), rad2deg(directionR) + 90, 0.5, 0.5, 1, 1);
		}
	} else { // Power
		if (drawAimIndicator_flashing >= 0) {
			float anglePar = atan2(player->vel.y, player->vel.x);
			float anglePer = anglePar + PI_2;
			float offsetPar4X = 4 * cos(anglePar);
			float offsetPar4Y = 4 * sin(anglePar);
			float offsetPer4X = 4 * cos(anglePer);
			float offsetPer4Y = 4 * sin(anglePer);

			float speed = pow(player->vel.x * player->vel.x + player->vel.y * player->vel.y, 1.0 / 3.0) * 18;

			float arrowStartX = player->pos.x + 2 * offsetPer4X + 3 * offsetPar4X;
			float arrowStartY = player->pos.y + 2 * offsetPer4Y + 3 * offsetPar4Y;
			float arrowEndX = arrowStartX + speed * cos(anglePar);
			float arrowEndY = arrowStartY + speed * sin(anglePar);

			gfx->drawLine(arrowStartX, arrowStartY, arrowEndX, arrowEndY, 1, 1);

			// Arrow at begin
			float arrowStartMidArrowX = arrowStartX + offsetPar4X;
			float arrowStartMidArrowY = arrowStartY + offsetPar4Y;
			gfx->drawLine(arrowStartX, arrowStartY, arrowStartMidArrowX + offsetPer4X,
						  arrowStartMidArrowY + offsetPer4Y, 1, 1);
			gfx->drawLine(arrowStartX, arrowStartY, arrowStartMidArrowX - offsetPer4X,
						  arrowStartMidArrowY - offsetPer4Y, 1, 1);

			// Arrow at end
			float arrowEndMidArrowX = arrowEndX - offsetPar4X;
			float arrowEndMidArrowY = arrowEndY - offsetPar4Y;
			gfx->drawLine(arrowEndX, arrowEndY, arrowEndMidArrowX + offsetPer4X, arrowEndMidArrowY + offsetPer4Y, 1, 1);
			gfx->drawLine(arrowEndX, arrowEndY, arrowEndMidArrowX - offsetPer4X, arrowEndMidArrowY - offsetPer4Y, 1, 1);
		}
	}
}

void drawLaunchSequence(int type, Player* player)
{
	if (drawLaunchSequence_aimModeTable == NULL) drawLaunchSequence_aimModeTable = loadSpritesheetAtPath("images/hints/aim_mode");

	if (type == 0) { // Aim
		gfx->drawBitmap(gfx->getTableBitmap(drawLaunchSequence_aimModeTable, 0), (LCD_COLUMNS - 116) / 2, 0, kBitmapUnflipped);
		drawLaunchSequence_framesSinceLaunched = 0;
	} else if (type == 1) { // Power
		gfx->drawBitmap(gfx->getTableBitmap(drawLaunchSequence_aimModeTable, 1), (LCD_COLUMNS - 116) / 2, 0, kBitmapUnflipped);
		drawLaunchSequence_framesSinceLaunched = 0;
	} else { // Launch!
		drawLaunchSequence_framesSinceLaunched += 1;

		float c = 3.50158;

		float t = (float)drawLaunchSequence_framesSinceLaunched / 50;
		float a = (c + 1) * pow(t, 3) - c * pow(t, 2);

		gfx->drawBitmap(gfx->getTableBitmap(drawLaunchSequence_aimModeTable, 2), (LCD_COLUMNS - 116) / 2, 0 - a * 18, kBitmapUnflipped);
	}
}

void drawRestartHint(int frame)
{
	if (!showHUD) return;
	float frameF = frame;
	frameF -= 25.0;
	if (frameF > 0.0) {
		frameF *= frameF / 10.0;
		clampf(&frameF, 0, 18);

		lazyLoadImageAtPath(restartHintImage, "images/hints/hint_restart.png");

		gfx->drawBitmap(restartHintImage, (LCD_COLUMNS - 79) / 2, frameF - 18, kBitmapUnflipped);
	}
}

void setShowHUD(PDMenuItem* menuItem)
{
	showHUD = sys->getMenuItemValue(menuItem);

	if (showHUD) {
		pd->file->unlink("hide_hud", 0);
	} else {
		SDFile* saveFile = pd->file->open("hide_hud", kFileWrite);

		pd->file->write(saveFile, "1", 2);

		pd->file->close(saveFile);
	}
}

void drawHUD(Player* player)
{
	if (!showHUD) return;
	if (player->pos.y > 180 && drawHUD_drawOnBottom) {
		drawHUD_drawOnBottom = false;
		startAnimation(&drawHUD_hudMoveAnimation);
	} else if (player->pos.y < 60 && !drawHUD_drawOnBottom) {
		drawHUD_drawOnBottom = true;
		startAnimation(&drawHUD_hudMoveAnimation);
	}
	tickAnimation(&drawHUD_hudMoveAnimation);

	// Direction
	int directionOffsetY;
	if (drawHUD_drawOnBottom) {
		directionOffsetY = lerp(0, 185, drawHUD_hudMoveAnimation.t);
	} else {
		directionOffsetY = lerp(185, 0, drawHUD_hudMoveAnimation.t);
	}
	float directionAngle = atan2(player->vel.y, player->vel.x);

	// REAL BUG FOUND (user-reported, right after the grey->white sweep):
	// this compass icon is 3 stacked layers - a black backdrop disc, a
	// slightly smaller inner disc (upstream: grey10 dither; the earlier
	// grey->white sweep changed it to solid kColorWhite), and a 2px
	// outline ring on top. The outline was still hardcoded to color `1`
	// (kColorWhite) - fine when the middle layer was a grey dither (real
	// visual contrast against a solid white ring), but once the middle
	// layer became solid white too, the white outline drawn on top of a
	// white disc is completely invisible, leaving what looks like one
	// flat white-filled circle with no visible structure at all. Fixed by
	// making the outline black instead - reads as a clean black ring
	// around a white disc (the black backdrop layer still shows as a
	// thin margin just outside the ring), matching the user's own
	// explicit "it should use black & white" follow-up.
	gfx->fillEllipse(0, directionOffsetY, 55, 55, 0.0, 0.0, 0);
	gfx->fillEllipse(2, directionOffsetY + 2, 51, 51, 0.0, 0.0, kColorWhite);
	gfx->drawEllipse(1, directionOffsetY + 1, 53, 53, 2, 0.0, 0.0, 0);

	int directionCenterX = 27;
	int directionCenterY = directionOffsetY + 27;
	float arrowPointX = directionCenterX + round(20 * cos(directionAngle));
	float arrowPointY = directionCenterY + round(20 * sin(directionAngle));
	// same white-on-white invisibility bug as the outline above, found by
	// the user immediately after that fix ("still not correct") - the
	// direction ARROW itself (the actual point of this HUD element) was
	// also hardcoded to color `1` (kColorWhite), drawn on top of the now-
	// solid-white inner disc. Fixed to black, same as the outline.
	gfx->drawLine(directionCenterX, directionCenterY, arrowPointX, arrowPointY, 1, 0);
	gfx->drawLine(arrowPointX, arrowPointY, directionCenterX + 15 * cos(directionAngle - 0.3),
				  directionCenterY + 15 * sin(directionAngle - 0.3), 1, 0);
	gfx->drawLine(arrowPointX, arrowPointY, directionCenterX + 15 * cos(directionAngle + 0.3),
				  directionCenterY + 15 * sin(directionAngle + 0.3), 1, 0);

	// Speed
	int speedometerOffsetY;
	if (drawHUD_drawOnBottom) {
		speedometerOffsetY = lerp(0, 190, drawHUD_hudMoveAnimation.t);
	} else {
		speedometerOffsetY = lerp(190, 0, drawHUD_hudMoveAnimation.t);
	}
	float clampedSpeed = sqrt(player->vel.x * player->vel.x + player->vel.y * player->vel.y) - 0.5;
	clampf(&clampedSpeed, -0.0, 3.5);

	if (clampedSpeed > 3.0) {
		float shakeLimit = (clampedSpeed - 3.0) * 10.0 + 1;
		clampedSpeed -= (rand() % (int)shakeLimit) / 10.0;
	}
	float speedRatio = clampedSpeed / 3.0;
	float speedAngle = (speedRatio - 1.0) * PI;

	lazyLoadImageAtPath(speedometerImage, "images/speedometer.png");
	gfx->drawBitmap(speedometerImage, 311, speedometerOffsetY, kBitmapUnflipped);

	int speedometerNeedleOriginX = 355;
	int speedometerNeedleOriginY = speedometerOffsetY + 43;
	gfx->drawLine(speedometerNeedleOriginX, speedometerNeedleOriginY,
				  round(speedometerNeedleOriginX + 30.0 * cos(speedAngle)),
				  round(speedometerNeedleOriginY + 30.0 * sin(speedAngle)), 1, 1);

	// 2x speed indicator
	if (!(player->pos.x >= -50 && player->pos.x < 450 && player->pos.y >= -50 && player->pos.y < 290)) {
		drawHUD_flashing++;
		if (drawHUD_flashing >= 0) {
			if (drawHUD_flashing >= 30) drawHUD_flashing = -30;

			lazyLoadImageAtPath(doubleSpeedIndicatorImage, "images/hints/2x_speed_hint.png");
			gfx->drawBitmap(doubleSpeedIndicatorImage, 383, speedometerOffsetY, kBitmapUnflipped);
		}
	}
}

// upstream builds this via `sys->formatString(&distanceStr, "%.3g%su",
// (double)distance, unit);` (3 significant figures + a "k"/none unit
// suffix) - no varargs/%-formatting on this dialect, so this hand-rolled
// helper reproduces the same "3 significant digits" rounding using this
// dialect's real itoa(), building the decimal point by string-splicing an
// integer scaled by 10^decimals.
void formatDistance3SigFig(float distance, int* out)
{
	int decimals;
	if (distance >= 100.0) decimals = 0;
	else if (distance >= 10.0) decimals = 1;
	else decimals = 2;

	float mult = pow(10.0, decimals);
	int scaled = round(distance * mult);

	int[16] digits;
	itoa(scaled, digits, 10);
	int digitsLen = strlen(digits);

	if (decimals == 0) {
		strcpy(out, digits);
		return;
	}

	// pad with leading zeros if there aren't enough digits for the decimal point
	while (digitsLen <= decimals) {
		int[16] padded;
		strcpy(padded, "0");
		strcat(padded, digits);
		strcpy(digits, padded);
		digitsLen = strlen(digits);
	}

	int splitAt = digitsLen - decimals;
	int[16] intPart;
	int[16] fracPart;
	strncpy(intPart, digits, splitAt);
	intPart[splitAt] = 0;
	strcpy(fracPart, &digits[splitAt]);

	strcpy(out, intPart);
	strcat(out, ".");
	strcat(out, fracPart);
}

void drawPlayerDistance(float distance, int centreX, int centreY)
{
	if (!showHUD) return;

	int[8] unit;
	unit[0] = 0;
	if (distance >= 1000.0) {
		unit[0] = 'k';
		unit[1] = 0;
		distance /= 1000.0;
	}

	int[32] numPart;
	formatDistance3SigFig(distance, numPart);

	int[40] distanceStr;
	strcpy(distanceStr, numPart);
	strcat(distanceStr, unit);
	strcat(distanceStr, "u");
	int distanceStrLen = strlen(distanceStr);

	int textWidth = gfx->getTextWidth(getFullCircleFont(), distanceStr, distanceStrLen, kASCIIEncoding, 0);
	int textHeight = gfx->getFontHeight(getFullCircleFont());

	gfx->setFont(getFullCircleFont());
	int textX = centreX - textWidth / 2;
	// this font's baked ink is a dithered dark grey, not pure black/white
	// (see level_select/draw.c's own note on the same font family) -
	// against the varied, often-dark space background this label draws
	// over, a small white backing box (matching the established fix used
	// everywhere else custom-font text needed to stay readable in this
	// port) guarantees legibility rather than hoping the grey shows up.
	gfx->fillRect(textX - 2, centreY - 2, textWidth + 4, textHeight + 4, kColorWhite);
	gfx->drawText(distanceStr, distanceStrLen, kASCIIEncoding, textX, centreY);
}

void drawSpaceshipmentTitle(bool restart)
{
	lazyLoadImageAtPath(titleImageUI, "images/title");

	if (restart) {
		startAnimation(&drawTitle_heightAnimation);
		drawTitle_framesSinceReached = 0;
		return;
	}

	tickAnimation(&drawTitle_heightAnimation);
	drawTitle_framesSinceReached++;

	gfx->drawBitmap(titleImageUI, 65, 240 - drawTitle_heightAnimation.t * 70, kBitmapUnflipped);

	if (drawTitle_framesSinceReached > 100) {
		gfx->setFont(getFullCircleFont());
		int[32] pressAStr;
		strcpy(pressAStr, "Press ");
		strcat(pressAStr, ICON_A_STR);
		strcat(pressAStr, " to continue");
		int len = strlen(pressAStr);
		int textWidth = gfx->getTextWidth(getFullCircleFont(), pressAStr, len, kASCIIEncoding, 0);
		int textHeight = gfx->getFontHeight(getFullCircleFont());
		// same white-backing-box fix as drawPlayerDistance/drawStartTitle -
		// see those functions' own comments for why.
		gfx->fillRect(128, 128, textWidth + 4, textHeight + 4, kColorWhite);
		gfx->drawText(pressAStr, len, kASCIIEncoding, 130, 130);
	}
}
