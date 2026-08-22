//
//  level.c
//
#include "level.h"
#include "../level_select/background.h"
#include "../level_select/current_level.h" // for goToNextLevel()
#include "../level_select/progress.h"		// for passing getLevelAttempts() to checkForToasts()
#include "../utils/alerts.h"
#include "../utils/enginesound.h"
#include "../utils/audio.h"
#include "../utils/deltatime.h"
#include "../utils/game_state.h"
#include "../utils/pd_pointer.h"
#include "../utils/rensutils.h" // for isPosOnScreen(), clampf and rad/deg conversion
#include "../utils/transitions.h"

#include "../level_select/draw.h"
#include "explosion.h"
#include "gravity.h"
#include "level_loader.h"
#include "toasts.h"
#include "trail.h"

AudioSample* crashSound = NULL;
AudioSample* winSound = NULL;
SamplePlayer* gameOverSoundPlayer = NULL;

Player initialPlayer, player;
Target target;
Planet* planets;
int planetsLen;
Wall* walls;
int wallsLen;

LevelData g_levelData;

#define kAimDirection 0
#define kAimPower 1
int aimMode = kAimDirection;
float aimPower, aimAngle;

PDButtons processAimInput_anyDpad = (kButtonUp | kButtonDown | kButtonLeft | kButtonRight);
int processAimInput_framesSinceDpadPressed = 0;

int drawLevel_framesOffScreen = 0;

void setGameRestarted(void)
{
	if (gameState == kStateFlying) plotTrailRestart(&player.pos);
	gameState = kStateAiming;
	aimMode = kAimDirection;
	player = initialPlayer;
	removeAlert();
	removeCurrentToast();
}

void goToLevelSelect(void)
{
	removeAlert();
	removeCurrentToast();
	gameState = kStateLevelSelect;
}
void quit(void)
{
	sys->removeAllMenuItems();
	transitionTo(&goToLevelSelect);
}
void goToEndCredits(void)
{
	sys->removeAllMenuItems();
	regenerateBackground();
	gameState = kStateEndCredits;
}

void processAimInput(PDButtons held, PDButtons pushed)
{
	processAimInput_framesSinceDpadPressed += 1;
	if (pushed & processAimInput_anyDpad) processAimInput_framesSinceDpadPressed = 0;
	bool isDPadRepeatPressed = processAimInput_framesSinceDpadPressed % 3 == 0 && processAimInput_framesSinceDpadPressed > 10;

	// Handled D-pad control. Holding instead of tapping will adjust the values at a greater rate
	if (pushed & kButtonUp) aimPower += 0.02;
	if (pushed & kButtonDown) aimPower -= 0.02;
	if (held & kButtonUp && isDPadRepeatPressed) aimPower += 0.05;
	if (held & kButtonDown && isDPadRepeatPressed) aimPower -= 0.05;
	if (pushed & kButtonLeft) aimAngle -= 0.5;
	if (pushed & kButtonRight) aimAngle += 0.5;
	if (held & kButtonLeft && isDPadRepeatPressed) aimAngle -= 1.0;
	if (held & kButtonRight && isDPadRepeatPressed) aimAngle += 1.0;

	// Handle crank (simulated via the L/R shoulder buttons on this shim)
	if (aimMode == kAimDirection) {
		aimAngle += sys->getCrankChange();

		if (pushed & kButtonA) aimMode = kAimPower;
	} else { // kAimPower
		aimPower += sys->getCrankChange() / 40;

		if (pushed & kButtonA) {
			gameState = kStateFlying;
			aimMode = kAimDirection;
			resetTrail();
			attemptLevel();
		}
		if (pushed & kButtonB) aimMode = kAimDirection;
	}

	clampf(&aimPower, 1.0, 3.0);
}

void playRocketSound(void)
{
	float positionalVolume = (float)(player.pos.x - LCD_COLUMNS / 2) / 100.0;
	clampf(&positionalVolume, -0.5, 0.5);

	float speed = player.vel.x * player.vel.x + player.vel.y * player.vel.y;

	updateEngineSound(0.08 + 0.05 * (0.5 - positionalVolume), 0.08 + 0.05 * (0.5 + positionalVolume), speed);
}

void drawLevel(void)
{
	cameraShake(gameState == kStateFlying || gameState == kStateCrashed);

	drawBackground(0, 0);
	drawBackgroundImage();

	if (gameState == kStateAiming) drawTrajectory(&player, planets, planetsLen, walls, wallsLen, 15, 4);
	if (gameState == kStateCrashed) drawExplosion();
	drawMothership(&initialPlayer.pos, aimAngle + 90);
	drawWalls(walls, wallsLen);
	drawPlanets(planets, planetsLen);
	drawTarget(&target, sys->getCurrentTimeMilliseconds() / 30);
	drawTrail();

	// Draw player
	if (gameState != kStateCrashed) drawPlayer(&player);

	// HUD
	if (gameState != kStateReachedTarget || !isLastLevel()) drawHUD(&player);
	if (gameState == kStateAiming) {
		drawLaunchSequence(aimMode, &player);
		drawAimIndicator(aimMode, &player);
	} else if (gameState == kStateFlying) {
		if (isPosOnScreen(player.pos.x, player.pos.y)) {
			drawLevel_framesOffScreen = 0;
		} else {
			drawLevel_framesOffScreen += 1;
		}

		drawLaunchSequence(2, &player);
		drawRestartHint(drawLevel_framesOffScreen);
	}

	if (gameState == kStateReachedTarget && isLastLevel()) drawSpaceshipmentTitle(false);
	drawCurrentToast();
}

// Menu-item callback adapters - upstream cast `transitionTo`/`quit`/
// `setShowHUD` directly to `void(*)(void*)` and relied on the real Playdate
// ABI silently accepting a mismatched function-pointer signature (an extra
// unused `void*` argument costs nothing on that calling convention). This
// dialect's function pointers are signature-checked
// (VIRCON32_C_DIALECT.md's function-pointer section), so that cast trick
// doesn't apply here - small adapters with the REAL required
// `void(void*)` signature are used instead.
void menuRestartCallback(void* userdata) { transitionTo(&setGameRestarted); }
void menuQuitCallback(void* userdata) { quit(); }
void menuHudCallback(void* userdata) { setShowHUD((PDMenuItem*)userdata); }

// Public functions

void setupLevelManager(void)
{
	setupEngineSound();

	// Game over sounds
	crashSound = snd->sample->load("sounds/explode.wav");
	winSound = snd->sample->load("sounds/level_complete.wav");
	gameOverSoundPlayer = snd->sampleplayer->newPlayer();
	snd->sampleplayer->setVolume(gameOverSoundPlayer, 0.5, 0.5);

	// REAL BUG FOUND (native emulator crash report: "ERROR: INVALID MEMORY
	// WRITE", IP traced via `-g program` debug symbols into misc.h's own
	// free() - VIRCON32_C_DIALECT.md section 17.4's technique): this used
	// to set these to `NULL` here, matching the "explicitly zero pointers
	// before the first free()+malloc() cycle" lesson from
	// games/pdxlander's own README - reasonable insurance in general, but
	// wrong here specifically. loadLevelData()'s very first call does
	// `free(data->planets)` before its first real malloc(), and misc.h's
	// own `free()` guards against a null pointer with `if(!ptr) return;` -
	// a check that assumes NULL is the same as literal integer 0. On this
	// platform NULL is -1, not 0 (VIRCON32_C_DIALECT.md section 12,
	// "memory address 0 is valid on Vircon32, so the null pointer is -1")
	// - so `!ptr` is false for ptr==NULL(-1), the guard never fires, and
	// free() proceeds to dereference `(malloc_block*)(-1) - 1` as if it
	// were a real allocation header, corrupting memory. In other words,
	// the standard library's own `free(NULL)` is NOT actually a safe
	// no-op on this dialect despite its own comment claiming so - a
	// platform-level gotcha, not a mistake in this port's own logic.
	// Fixed by never calling free() on a not-yet-allocated pointer at all:
	// pre-allocate one real (tiny, immediately-replaced) block for each
	// field instead of using NULL as a "nothing here yet" sentinel.
	g_levelData.planets = malloc(sizeof(Planet));
	g_levelData.walls = malloc(sizeof(Wall));
}

// The game state must be manually changed after loading the level
void loadLevel(int levelIndex)
{
	loadLevelData(levelIndex, &g_levelData);

	initialPlayer = g_levelData.initialPlayer;
	target = g_levelData.target;
	planets = g_levelData.planets;
	planetsLen = g_levelData.planetsLen;
	walls = g_levelData.walls;
	wallsLen = g_levelData.wallsLen;

	regenerateBackground();
	clearAntiPlanetParticles();
	resetTrail();
	checkForToasts(selectedLevel, getLevelAttempts(selectedLevel));

	player = initialPlayer;
	aimAngle = sys->getCrankAngle() - 90;
	aimPower = 2.0;
	aimMode = kAimDirection;

	sys->removeAllMenuItems();

	bool hudFileExists = pd->file->stat("hide_hud", NULL) != 0;
	PDMenuItem* hudCheckBox = sys->addCheckmarkMenuItem("Show HUD", hudFileExists, &menuHudCallback, NULL);
	sys->setMenuItemUserdata(hudCheckBox, hudCheckBox);
	setShowHUD(hudCheckBox);

	sys->addMenuItem("Restart", &menuRestartCallback, NULL);
	sys->addMenuItem("Quit to Menu", &menuQuitCallback, NULL);
}

void levelProcess(void)
{
	PDButtons held, pushed;
	sys->getButtonState(&held, &pushed, NULL);

	if (gameState == kStateAiming) {
		processAimInput(held, pushed);

		// Set the player's starting velocity based on the input values
		float radAimAngle = deg2rad(aimAngle);
		player.vel.x = aimPower * cos(radAimAngle);
		player.vel.y = aimPower * sin(radAimAngle);
	} else if (gameState == kStateFlying) {
		if (pushed & kButtonA && !isTransitioning()) {
			playClickSound();
			transitionTo(&setGameRestarted);
		}

		bool playerNearScreen =
			(player.pos.x >= -100 && player.pos.x < 500 && player.pos.y >= -100 && player.pos.y < 340);
		int physicsTickRepeat = round(deltaTime) * (2 - playerNearScreen);

		for (int i = 0; i < physicsTickRepeat; i++) {
			bool hasCrashedIntoPlanet = gravitatePlayer(&player, planets, planetsLen);
			bool hasCrashedIntoWall = isPlayerCollidingWithWalls(&player, walls, wallsLen);

			addNextTrailPosition(&player.pos);

			if (hasCrashedIntoPlanet || hasCrashedIntoWall) { // Exit draw loop early
				plotTrailX(&player.pos);
				gameState = kStateCrashed;
				cameraShake(false); // Reset camera shake
				spawnAlert(kAlertDied);

				stopEngineSound();
				playSample(gameOverSoundPlayer, crashSound);

				newExplosion(&player.pos);
			}

			if (isTouchingTarget(&player, &target)) {
				gameState = kStateReachedTarget;
				if (!isLastLevel()) {
					spawnAlert(kAlertWon);
				} else {
					drawSpaceshipmentTitle(true); // reset fly-in animation
				}
				markLevelComplete();

				stopEngineSound();
				playSample(gameOverSoundPlayer, winSound);
			}

			// REAL BUG FOUND (user report: "remove the audio when the
			// aircraft launches it also kept playing" - the engine sound
			// kept playing right through a crash/landing): this call used
			// to run UNCONDITIONALLY, every single loop iteration,
			// regardless of whether the crash/target-reached branches just
			// above had ALREADY called stopEngineSound() this exact
			// iteration. stopEngineSound() sets a `g_rocketPlaying` flag
			// back to false; playRocketSound() -> updateEngineSound() reads
			// that same flag to decide whether to (re)start playback - so
			// the unconditional trailing call immediately saw "not
			// playing" and started the very engine sound that had just been
			// stopped, in the same frame, undoing the stop before the
			// player ever heard it. Fixed by only keeping the engine sound
			// running while still genuinely Flying, and stopping the
			// physics loop for this frame the moment that's no longer true
			// - extra ticks after a crash/landing would otherwise keep
			// simulating gravity on a body no longer being flown anyway.
			if (gameState != kStateFlying) break;
			playRocketSound();
		}

	} else if (gameState == kStateCrashed) {
		if (pushed & kButtonB && !isTransitioning()) {
			playClickSound();
			quit();
		}
		if (pushed & kButtonA && !isTransitioning()) {
			playClickSound();
			transitionTo(&setGameRestarted);
		}

		processExplosionPhysics(planets, planetsLen);

		player.vel.x *= 0.92;
		player.vel.y *= 0.92;

	} else if (gameState == kStateReachedTarget) {
		if (pushed & kButtonA && isLastLevel() && !isTransitioning()) {
			playClickSound();
			transitionTo(&goToEndCredits);
		}

		if (pushed & kButtonB && !isTransitioning()) {
			playClickSound();
			quit();
		}
		if (pushed & kButtonA && !isTransitioning()) {
			playClickSound();
			transitionTo(&goToNextLevel);
		}

		// Smoothly move player into the middle of the target
		player.pos.x += (target.pos.x - player.pos.x) / 5.0;
		player.pos.y += (target.pos.y - player.pos.y) / 5.0;
		player.vel.x *= 0.95;
		player.vel.y *= 0.95;
	}

	drawLevel();
}
