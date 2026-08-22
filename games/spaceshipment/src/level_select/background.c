//
//  background.c
//
#include "background.h"
#include "../level/gravity.h"
#include "../utils/pd_pointer.h"
#include "../utils/rensutils.h" // for remEuclid()

// Stars
#define STAR_TABLES_LEN 4
LCDBitmapTable*[STAR_TABLES_LEN] starTables;
int[STAR_TABLES_LEN] starTableLengths;

#define STAR_LEN 400
struct Star {
	int x, y;
	int typeIndex, animation, animationInterval;
	float parallax; // effect of the offset on the star
};
Star[STAR_LEN] stars;

// Flybys
#define FLYBYS_LEN 6
LCDBitmapTable*[FLYBYS_LEN] flyByTables;
int[FLYBYS_LEN] flyByTableLens;
bool[FLYBYS_LEN] flyByHasTrail = {true, true, true, true, false, false};

int flyByPosX, flyByPosY;
Vec2F flyByVel;
int flyByIndex;
LCDBitmapFlip flyByImageFlip = kBitmapUnflipped;

// Flyby trail
#define TRAIL_PARTICLES_LEN 120
struct TrailParticle {
	int x, y;
	int lifetime;
};
TrailParticle[TRAIL_PARTICLES_LEN] trailParticles;

bool processFlyBy_hasFlyByBeenOnScreen = false;
int processFlyBy_frameIndex;
int processFlyBy_tick = 0;
int drawBackground_framesSinceFlyBy = 0;

void processFlyByTrail(int parallaxX, int parallaxY)
{
	int spawnedThisFrame = 0;

	for (int i = 0; i < TRAIL_PARTICLES_LEN; i++) {
		if (trailParticles[i].lifetime > 0) { // Process existing particles
			gfx->setPixel(trailParticles[i].x + parallaxX, trailParticles[i].y + parallaxY, 1);
			trailParticles[i].lifetime -= 1;
		} else if ((flyByIndex != -1) && flyByHasTrail[flyByIndex] && spawnedThisFrame < 12) { // Spawn particle
			spawnedThisFrame++;
			trailParticles[i].lifetime = 9 + rand() % 4;
			int range = 3;
			for (int j = 1; j < 5; j++) {
				if (rand() % j == 0) {
					range = j * 2 + 1;
					trailParticles[i].lifetime -= j * j - 2;
					break;
				}
			}
			trailParticles[i].x = flyByPosX + flyByVel.x * 2 + 16 + (rand() % (range * 2)) - range;
			trailParticles[i].y = flyByPosY + flyByVel.y * 2 + 16 + (rand() % (range * 2)) - range;
		}
	}
}

void spawnFlyBy(int parallaxX, int parallaxY)
{
	// Create a flyby
	if (rand() % 2 == 0) { // Left and right edges
		if (rand() % 2 == 0) {
			flyByPosX = -32;
		} else {
			flyByPosX = LCD_COLUMNS;
		}
		flyByPosY = rand() % (LCD_ROWS - 32);
	} else { // Top and bottom edges
		if (rand() % 2 == 0) {
			flyByPosY = -32;
		} else {
			flyByPosY = LCD_ROWS;
		}
		flyByPosX = rand() % (LCD_COLUMNS - 32);
	}

	float angle = atan2(LCD_ROWS / 2 - flyByPosY, LCD_COLUMNS / 2 - flyByPosX) + deg2rad(rand() % 90 - 45);
	flyByVel.x = 5.0 * cos(angle);
	flyByVel.y = 5.0 * sin(angle);

	flyByPosX -= parallaxX;
	flyByPosY -= parallaxY;

	flyByIndex = rand() % FLYBYS_LEN;
	if (flyByVel.x > 0) {
		flyByImageFlip = kBitmapUnflipped;
	} else {
		flyByImageFlip = kBitmapFlippedX;
	}
}

void processFlyBy(int parallaxX, int parallaxY)
{
	// Move the flyby
	flyByPosX += flyByVel.x;
	flyByPosY += flyByVel.y;
	int flyByParallaxX = flyByPosX + parallaxX;
	int flyByParallaxY = flyByPosY + parallaxY;

	// If flyby is on screen
	if (flyByParallaxX < LCD_COLUMNS && flyByParallaxX > -32 && flyByParallaxY < LCD_ROWS && flyByParallaxY > -32) {
		processFlyBy_hasFlyByBeenOnScreen = true;
	} else if (processFlyBy_hasFlyByBeenOnScreen) {
		processFlyBy_hasFlyByBeenOnScreen = false;
		flyByIndex = -1; // Remove active flyby
		return;
	}

	// Animate flyby
	// NOTE: upstream indexes `flyByTableLens[frameIndex]` here (the
	// ANIMATION frame counter, not which flyby TYPE is active) - almost
	// certainly a transcription bug (checking the wrong array dimension),
	// caught while porting, not by any runtime test. Harmless on real
	// hardware in practice (frameIndex rarely exceeds ~4, and every real
	// flyByTableLens entry is >= 1, so it doesn't index out of bounds -
	// just occasionally wraps a flyby's animation one frame early/late
	// against its OWN true frame count). Fixed here to index by
	// `flyByIndex` (which flyby type is actually animating) instead, since
	// this port has to write the indexing out explicitly anyway (`size_t`
	// -> `int`) and reproducing a provable off-by-wrong-variable bug on
	// purpose would be worse than fixing it, matching this project's own
	// established convention (see e.g. games/kaesugaesu's README).
	processFlyBy_tick += 1;
	if (processFlyBy_tick >= 2) {
		processFlyBy_tick = 0;
		processFlyBy_frameIndex += 1;
		if (processFlyBy_frameIndex >= flyByTableLens[flyByIndex]) {
			processFlyBy_frameIndex = 0;
		}
	}

	LCDBitmap* flyByBitmap = gfx->getTableBitmap(flyByTables[flyByIndex], processFlyBy_frameIndex);
	gfx->drawBitmap(flyByBitmap, flyByParallaxX, flyByParallaxY, flyByImageFlip);
}

// Public functions

void setupBackground(void)
{
	starTables[0] = loadSpritesheetAtPath("images/background/star0");
	starTables[1] = loadSpritesheetAtPath("images/background/star1");
	starTables[2] = loadSpritesheetAtPath("images/background/star2");
	starTables[3] = loadSpritesheetAtPath("images/background/star3");

	flyByTables[0] = loadSpritesheetAtPath("images/background/flyby_ufo");
	flyByTables[1] = loadSpritesheetAtPath("images/background/flyby_ufo2");
	flyByTables[2] = loadSpritesheetAtPath("images/background/flyby_rocket");
	flyByTables[3] = loadSpritesheetAtPath("images/background/flyby_rock");
	flyByTables[4] = loadSpritesheetAtPath("images/background/flyby_satellite");
	flyByTables[5] = loadSpritesheetAtPath("images/background/flyby_package");

	for (int i = 0; i < FLYBYS_LEN; i++) {
		gfx->getBitmapTableInfo(flyByTables[i], &flyByTableLens[i], NULL);
	}
	for (int i = 0; i < STAR_TABLES_LEN; i++) {
		gfx->getBitmapTableInfo(starTables[i], &starTableLengths[i], NULL);
	}

	regenerateBackground();
}

void regenerateBackground(void)
{
	for (int i = 0; i < STAR_LEN; i++) {
		stars[i].x = rand() % LCD_COLUMNS * 2;
		stars[i].y = rand() % LCD_ROWS * 2;
		stars[i].animation = 0;
		stars[i].parallax = (5.0 + (rand() % 11)) / 10.0;

		// Star type distribution
		int v = rand() % 200;
		if (v < 80) {
			stars[i].typeIndex = 0;
		} else if (v < 140) {
			stars[i].typeIndex = 1;
		} else if (v < 199) {
			stars[i].typeIndex = 2;
		} else {
			stars[i].typeIndex = 3;
		}
	}

	flyByIndex = -1; // Remove active flyby
	for (int i = 0; i < TRAIL_PARTICLES_LEN; i++) {
		trailParticles[i].lifetime = 0;
	}
}

void drawBackground(int offsetX, int offsetY)
{
	// Draw stars
	for (int i = 0; i < STAR_LEN; i++) {
		// Random chance to begin animating, go through every frame in the star at 11 frame intervals
		if (stars[i].animation > 0) {
			stars[i].animationInterval += 1;
			if (stars[i].animationInterval > 10) {
				stars[i].animationInterval = 0;
				stars[i].animation += 1;
				if (stars[i].animation >= starTableLengths[stars[i].typeIndex]) {
					stars[i].animation = 0;
				}
			}
		} else if (rand() % 2000 == 0) {
			stars[i].animation = 1;
		}

		int posX = remEuclid(stars[i].parallax * offsetX + stars[i].x + 17, LCD_COLUMNS * 2 + 17) - 17;
		int posY = remEuclid(stars[i].parallax * offsetY + stars[i].y + 17, LCD_ROWS * 2 + 17) - 17;

		// Skip drawing if the sprite is one of the ones off-screen
		if (posX > LCD_COLUMNS || posY > LCD_ROWS) continue;

		LCDBitmap* texture = gfx->getTableBitmap(starTables[stars[i].typeIndex], stars[i].animation);
		gfx->drawBitmap(texture, posX, posY, kBitmapUnflipped);
	}

	// FlyBy
	processFlyByTrail(offsetX * 5, offsetY * 5);
	if (flyByIndex == -1) {
		if (drawBackground_framesSinceFlyBy < 80) {
			drawBackground_framesSinceFlyBy += 1;
		} else if (rand() % 300 == 0) {
			spawnFlyBy(offsetX * 5, offsetY * 5);
			drawBackground_framesSinceFlyBy = 0;
		}
	} else {
		processFlyBy(offsetX * 5, offsetY * 5);
	}
}
