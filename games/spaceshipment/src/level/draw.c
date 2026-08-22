//
//  draw.c
//
#include "../level_select/draw.h"
#include "../utils/animation.h" // for animating the HUD moving
#include "../utils/fonts.h"		// using FullCircle in drawSpaceshipmentTitle
#include "../utils/pd_pointer.h"
#include "../utils/rensutils.h" // for PI, PI_2 and PI_4
#include "draw_ui.h"   // for drawPlayerDistance

LCDBitmap* backgroundImage = NULL;

LCDBitmap* mothershipImage = NULL;
LCDBitmap* playerImage = NULL;

float cameraShake_shakeAmount = 0;
int cameraShake_reduceFlashing = -1; // -1 unset, 0 dont reduce, 1 reduce

// Public functions

void cameraShake(bool doShake)
{
	if (cameraShake_reduceFlashing == -1) cameraShake_reduceFlashing = sys->getReduceFlashing();

	if (doShake && !cameraShake_reduceFlashing) {
		if (cameraShake_shakeAmount > 0) {
			cameraShake_shakeAmount -= 0.04;
			int shakeRange = 2 * cameraShake_shakeAmount;
			if (shakeRange > 0) {
				gfx->setDrawOffset((cameraShake_shakeAmount - rand() % shakeRange) / 2,
									(cameraShake_shakeAmount - rand() % shakeRange) / 2);
			}
		}
	} else {
		gfx->setDrawOffset(0, 0);
		cameraShake_shakeAmount = 3;
	}
}

void setBackgroundImage(LCDBitmap* newImage)
{
	gfx->freeBitmap(backgroundImage);
	backgroundImage = newImage;
}

void drawBackgroundImage(void)
{ // TODO: Don't shake rock images
	if (backgroundImage != NULL) gfx->drawBitmap(backgroundImage, 0, 0, kBitmapUnflipped);
}

void drawMothership(Vec2F* pos, float degrees)
{
	lazyLoadImageAtPath(mothershipImage, "images/mothership.png");

	gfx->drawRotatedBitmap(mothershipImage, pos->x, pos->y, degrees, 0.5, 0.5, 2.65, 2.65);
}

void drawPlayer(Player* player)
{
	lazyLoadImageAtPath(playerImage, "images/player.png");

	float degrees = rad2deg(atan2(player->vel.y, player->vel.x) - PI_2);
	gfx->drawRotatedBitmap(playerImage, player->pos.x, player->pos.y, degrees, 0.5, 0.5, 2.5, 2.5);

	// Player indicator
	if (!isPosOnScreen(player->pos.x, player->pos.y)) {
		int offScreenIndicatorX = player->pos.x;
		int offScreenIndicatorY = player->pos.y;
		clamp(&offScreenIndicatorX, 40, LCD_COLUMNS - 40);
		clamp(&offScreenIndicatorY, 40, LCD_ROWS - 40);

		// Draw arrow
		float angle = -atan2(player->pos.x - offScreenIndicatorX, player->pos.y - offScreenIndicatorY) + PI_2;

		gfx->fillTriangle(offScreenIndicatorX + cos(angle) * 35, offScreenIndicatorY + sin(angle) * 35,
						   offScreenIndicatorX + cos(angle - PI_4) * 20, offScreenIndicatorY + sin(angle - PI_4) * 20,
						   offScreenIndicatorX + cos(angle + PI_4) * 20, offScreenIndicatorY + sin(angle + PI_4) * 20,
						   1);

		gfx->fillEllipse(offScreenIndicatorX - 20, offScreenIndicatorY - 20, 40, 40, 0, 0, 0);
		gfx->drawEllipse(offScreenIndicatorX - 20, offScreenIndicatorY - 20, 40, 40, 2, 0, 0, 1);

		float distanceToPlayer = sqrt((offScreenIndicatorX - player->pos.x) * (offScreenIndicatorX - player->pos.x) +
									   (offScreenIndicatorY - player->pos.y) * (offScreenIndicatorY - player->pos.y));
		float scale = 3.0 / (distanceToPlayer / 1000 + 1);
		clampf(&scale, 1.4, 2.5);

		int offScreenDrawY;
		if (offScreenIndicatorY > 120) {
			offScreenDrawY = offScreenIndicatorY - 37;
		} else {
			offScreenDrawY = offScreenIndicatorY + 22;
		}

		gfx->drawRotatedBitmap(playerImage, offScreenIndicatorX, offScreenIndicatorY, degrees, 0.5, 0.5, scale, scale);

		drawPlayerDistance(distanceToPlayer, offScreenIndicatorX, offScreenDrawY);
	}
}

void drawTarget(Target* target, float offsetDegrees)
{
	int radius = target->size;
	int segments = 6;
	float segment_size = 40;

	for (int i = 0; i < segments; i++) {
		gfx->drawEllipse(target->pos.x - radius, target->pos.y - radius, radius * 2, radius * 2, 2,
						  360 / segments * i + offsetDegrees, 360 / segments * i + segment_size + offsetDegrees, 1);
	}
}

void drawWalls(Wall* walls, int len)
{
	for (int i = 0; i < len; i++) {
		Wall wall = walls[i];

		gfx->drawLine(wall.x1, wall.y1, wall.x2, wall.y2, 2, 1);
	}
}

void drawTrajectory(Player* bodyIn, Planet* planets, int planetsLen, Wall* walls, int wallsLen, int count, int spacing)
{
	// upstream took `Player body` BY VALUE specifically to get a free copy
	// it could simulate forward without mutating the caller's real player -
	// this dialect can't pass a 4-word struct by value across a function
	// boundary at all, so the copy is made explicitly here instead.
	Player body = *bodyIn;

	int lastPosX = round(body.pos.x);
	int lastPosY = round(body.pos.y);

	for (int n = 0; n < count; n++) {
		for (int i = 0; i < spacing; i++) {
			bool hasCrashedIntoPlanet = gravitatePlayer(&body, planets, planetsLen);
			bool hasCrashedIntoWall = isPlayerCollidingWithWalls(&body, walls, wallsLen);

			if (hasCrashedIntoPlanet || hasCrashedIntoWall) { // Exit draw loop early
				n = count;
				i = spacing;
			}
		}

		if (isPosOnScreen(lastPosX, lastPosY) || isPosOnScreen(body.pos.x, body.pos.y)) {
			// upstream draws this with a dithered 50%-grey LCDPattern
			// (`grey50`) - real bug found (session 11, follow-up): this
			// shim's drawLine() width>1 path (a single rotozoomed-rect GPU
			// draw call) has no pattern-color handling at all, so the
			// pattern's raw pointer VALUE was getting silently
			// reinterpreted as a solid LCDColor integer, rendering as
			// whatever undefined tint that resolved to. Per direct
			// instruction, fixed the simple way (a plain solid color,
			// not a shim-level pattern-rendering extension) - matches
			// this project's own established precedent for this exact
			// class of fix (see games/worm's own "cave walls" pattern ->
			// solid-color simplification in CLAUDE.md). Solid white reads
			// clearly against this game's space/starfield background,
			// where the original grey dither would have been faint.
			gfx->drawLine(lastPosX, lastPosY, round(body.pos.x), round(body.pos.y), 2, kColorWhite);
		}
		lastPosX = round(body.pos.x);
		lastPosY = round(body.pos.y);
	}
}
