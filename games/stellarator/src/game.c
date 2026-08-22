#include "game.h"
#include "utils.h"
#include "stage.h"
#include "math.h"
#include "string.h"
#include "misc.h"


#define FILE_SCOREBOARD "scoreboard"

// Ported for the Vircon32 dialect - see games/stellarator/README.md for
// the full write-up. Real changes from upstream, beyond utils.h/stage.h/
// ball.h's own header comments (which this file inherits: no typedef'd
// anonymous structs/enums, `Type[N] name;` array order, no unsigned, no
// 'f'/'u' literal suffixes, `const char*` -> `int*`):
//  - `#include <stdlib.h>`/`<stdio.h>`/`<stdbool.h>` dropped (no stdio.h
//    at all on this platform; `stdlib.h`'s `malloc`/`free`/`memset` come
//    from this platform's own `misc.h` instead; `bool` is native).
//  - **The entire procedural audio pipeline is gone.** Upstream builds
//    each of these 11 sounds AT RUNTIME via `CreateAudioSample(pd, data)`
//    (utils.c's `_CreateAudioSample`, driven by the `AudioDataXxx[]`
//    tables that used to live here) calling
//    `pd->sound->sample->newSampleFromData()`. Vircon32's SPU has no
//    opcode to create or upload a sound at runtime at all - this shim's
//    `newSampleFromData` cannot get a real implementation on this
//    hardware (same limitation already documented for runtime bitmap
//    creation). Instead, `tools/gen_sounds.py` bakes the exact same
//    synthesis algorithm (verbatim transcription of the `AudioDataXxx[]`
//    tables that used to be declared here) into 11 WAV files AT BUILD
//    TIME, registered by src/vircon_assets.c; every
//    `CreateAudioSample(Game.mPd, AudioDataXxx)` call site below became
//    `Game.mPd->sound->sample->load("sound/xxx")` - a real, already-
//    implemented bridge (loads the pre-baked sound by its registered
//    path, exactly like `loadImageAtPath`/`loadFont` already do for
//    images/fonts on this platform). The 4 sounds that use a `Noise`/
//    `NoiseSquare` shape are NOT randomized fresh each run like upstream
//    (baked once at build time) - see gen_sounds.py's own header comment.
//  - `snprintf`-built strings ("%04d", "%02d:%02d", "Score: %d", ...) ->
//    `strcpy`/`strcat`/`AppendIntPadded` (utils.c) - no printf family
//    exists on this platform.
//  - `static char buffer[128];`/`[64]` (function-local persistent
//    buffers) -> plain non-static `int[128]`/`int[64] buffer;` - safe
//    because every use always `strcpy`s a fresh value into `buffer` before
//    ever `strcat`-ing onto it (no read-before-write), so a fresh
//    (garbage-content) automatic array each call is equivalent to the
//    original's static one.
//  - `memset(&Game.mScoreboard, sizeof(Game.mScoreboard), 0);` - upstream
//    has its value/size arguments SWAPPED (zeroes 0 bytes, a no-op bug -
//    harmless in practice since globals are already zero-initialized).
//    Fixed to the correct argument order while porting (trivial, and
//    `sizeof`/`memset` both speak words on this platform anyway, so no
//    further adjustment needed).
//  - `for (...; i++, ind++)` (comma operator in a for-loop's increment
//    clause) is REJECTED by this dialect's parser ("expected ')'") -
//    `AddScore`'s two loops compute `ind` from `i` inside the loop body
//    instead of maintaining it as a second running counter.

SGame Game;
SStage Stage;

//========================================================================================================
// Static data

SStageConfig[4] StageConfigs = {
	{ 0, 3, 13, 0, 0, 0} ,
	{ 1, 3, 13, 3, 180, 90} ,
	{ 2, 3, 13, 4, 120, 60} ,
	{ 3, 3, 13, 5, 90, 30}
};

int*[5] MenuStrings = {
	"Tutorial",
	"Easy",
	"Normal",
	"Hard",
	"Scoreboard"
};

//========================================================================================================

void LoadScoreboard()
{
	SDFile* file = Game.mPd->file->open(FILE_SCOREBOARD, kFileReadData);
	if (file != NULL)
	{
		Game.mPd->file->read(file, &Game.mScoreboard, sizeof(Game.mScoreboard));
		Game.mPd->file->close(file);
	}
	else
	{
		memset(&Game.mScoreboard, 0, sizeof(Game.mScoreboard));
	}
}

void SaveScoreboard()
{
	SDFile* file = Game.mPd->file->open(FILE_SCOREBOARD, kFileWrite);
	if (file != NULL)
	{
		Game.mPd->file->write(file, &Game.mScoreboard, sizeof(Game.mScoreboard));
	}
	Game.mPd->file->close(file);

}

void AddScore(int score, int level)
{
	int indToWrite = -1;
	int scoreOverriden = 0;
	for (int i=0; i<MAX_SCORES; i++)
	{
		int ind = level * MAX_SCORES + i;
		if (score > Game.mScoreboard[ind])
		{
			indToWrite = i;
			scoreOverriden = Game.mScoreboard[ind];
			Game.mScoreboard[ind] = score;
			break;
		}
	}
	if (indToWrite != -1)
	{
		for (int i = indToWrite+1; i < MAX_SCORES; i++)
		{
			int ind = level * MAX_SCORES + i;
			int tmp = Game.mScoreboard[ind];
			Game.mScoreboard[ind] = scoreOverriden;
			scoreOverriden = tmp;
		}
	}
	SaveScoreboard();
}

void DrawGeneralBackground(int x, int y, bool title)
{
	Game.mPd->graphics->drawBitmap(Game.mResources.mMenuBackground, x, y, kBitmapUnflipped);
	Game.mPd->graphics->drawBitmap(Game.mResources.mMenuFrame, x, y, kBitmapUnflipped);
	Game.mPd->graphics->drawBitmap(Game.mResources.mMenuLogo, SCREEN_WIDTH/2 - 64 + 120, 75, kBitmapUnflipped);
	Game.mPd->graphics->drawBitmap(Game.mResources.mMenuLogo, SCREEN_WIDTH/2 - 64 - 120, 75, kBitmapUnflipped);
	if (title)
	{
		Game.mPd->graphics->drawBitmap(Game.mResources.mMenuTitle, SCREEN_WIDTH / 2 - 128 + x, 16 + y, kBitmapUnflipped);
	}
}

void UpdateMenu()
{
	DrawGeneralBackground(0, 0, true);

	Game.mPd->graphics->setFont(Game.mResources.mFont);
	int x = SCREEN_WIDTH / 2;
	Game.mPd->graphics->fillRect(SCREEN_WIDTH / 2-60, 90, 120, 120, kColorWhite);
	Game.mPd->graphics->drawRect(SCREEN_WIDTH / 2-60, 90, 120, 120, kColorBlack);
	for (int i=0; i<5; i++)
	{
		int y = 100 + i * 20;
		DrawText(Game.mPd, MenuStrings[i], x, y , Game.mResources.mFont, true);
		if (i == Game.mMenu.mIndexSel)
		{
			Game.mPd->graphics->drawBitmap(Game.mResources.mMarkerMenu, x-16 - 50, y, kBitmapUnflipped);
			Game.mPd->graphics->drawBitmap(Game.mResources.mMarkerMenu, x+50, y, kBitmapFlippedX);
		}
	}

	PDButtons current;
	PDButtons pushed;
	Game.mPd->system->getButtonState(&current, &pushed, NULL);
	if (pushed & kButtonUp)
	{
		if (Game.mMenu.mIndexSel > 0)
		{
			Game.mMenu.mIndexSel--;
			Game.mPd->sound->sampleplayer->setSample(Game.mSamplePlayer, Game.mResources.mAudio.mSampleMenuSelect);
			Game.mPd->sound->sampleplayer->play(Game.mSamplePlayer, 1, 1.0);
		}

	}
	else if (pushed & kButtonDown)
	{
		if (Game.mMenu.mIndexSel < 4)
		{
			Game.mMenu.mIndexSel++;
			Game.mPd->sound->sampleplayer->setSample(Game.mSamplePlayer, Game.mResources.mAudio.mSampleMenuSelect);
			Game.mPd->sound->sampleplayer->play(Game.mSamplePlayer, 1, 1.0);
		}

	}
	else if (pushed & kButtonA)
	{
		Game.mPd->sound->sampleplayer->setSample(Game.mSamplePlayer, Game.mResources.mAudio.mSampleMenuClick);
		Game.mPd->sound->sampleplayer->play(Game.mSamplePlayer, 1, 1.0);
		if (Game.mMenu.mIndexSel > 0 && Game.mMenu.mIndexSel < 4)
		{
			StageInit(&Stage, &StageConfigs[Game.mMenu.mIndexSel]);
			Game.mMode = EMode_InGame;
		}
		else if (Game.mMenu.mIndexSel == 4)
		{
			Game.mMode = EMode_Scoreboard;
		}
		else if (Game.mMenu.mIndexSel == 0)
		{
			StageInit(&Stage, &StageConfigs[Game.mMenu.mIndexSel]);
			Game.mMode = EMode_Tutorial;
		}
	}
}

void UpdateSplashScreen()
{
	Game.mSplash.mTicks++;
	Game.mPd->graphics->drawBitmap(Game.mResources.mMenuBackground, 0, 0, kBitmapUnflipped);

	if (Game.mSplash.mFlag == 0)
	{
		if (Game.mSplash.mTicks > 2)
		{
			// Load Sounds Part 2
			Game.mResources.mAudio.mSampleInGameShoot = Game.mPd->sound->sample->load("sound/shoot");
			Game.mResources.mAudio.mSampleInMergeDone = Game.mPd->sound->sample->load("sound/mergedone");

			Game.mSplash.mFlag = 1;
			Game.mSplash.mTicks = 0;
			Game.mSplash.mY = -200;
			Game.mSplash.mX = -200;

		}
		DrawText(Game.mPd, "Hegodi Games", SCREEN_WIDTH / 2, 200, Game.mResources.mFont, true);
	}
	if (Game.mSplash.mFlag == 1)
	{
		DrawText(Game.mPd, "Hegodi Games", SCREEN_WIDTH / 2, 200, Game.mResources.mFont, true);
		Game.mPd->graphics->drawBitmap(Game.mResources.mMenuTitle, SCREEN_WIDTH/2 - 128, Game.mSplash.mY + 10, kBitmapUnflipped);
		Game.mPd->graphics->drawBitmap(Game.mResources.mMenuLogo, SCREEN_WIDTH/2 - 64 + 120, Game.mSplash.mX + 75, kBitmapUnflipped);
		Game.mPd->graphics->drawBitmap(Game.mResources.mMenuLogo, SCREEN_WIDTH/2 - 64 - 120, Game.mSplash.mX + 75, kBitmapUnflipped);

		float factor = 5.0 / (1.0 + Game.mSplash.mTicks);
		float factorSqr = factor * factor;
		Game.mSplash.mY = -200 * cos(Game.mSplash.mTicks/2.0) * factorSqr;
		Game.mSplash.mX = -200 * cos(Game.mSplash.mTicks/4.0) * factorSqr;

		if (Game.mSplash.mTicks > 30)
		{
			// Load Sounds Part 3
			Game.mResources.mAudio.mSampleInMergeFail = Game.mPd->sound->sample->load("sound/mergefail");
			Game.mResources.mAudio.mSampleCountdown1 = Game.mPd->sound->sample->load("sound/countdown1");
			Game.mResources.mAudio.mSampleCountdown2 = Game.mPd->sound->sample->load("sound/countdown2");
			Game.mResources.mAudio.mSampleCountdown3 = Game.mPd->sound->sample->load("sound/countdown3");

			Game.mSplash.mFlag = 2;
			Game.mSplash.mTicks = 0;
			Game.mSplash.mX = 0;
			Game.mSplash.mY = 0;
		}
	}
	else if (Game.mSplash.mFlag == 2)
	{
		Game.mPd->graphics->drawBitmap(Game.mResources.mMenuFrame, Game.mSplash.mX, Game.mSplash.mY + SCREEN_HEIGHT, kBitmapUnflipped);
		Game.mPd->graphics->drawBitmap(Game.mResources.mMenuTitle, SCREEN_WIDTH / 2 - 128, 16, kBitmapUnflipped);
		Game.mPd->graphics->drawBitmap(Game.mResources.mMenuLogo, SCREEN_WIDTH/2 - 64 + 120, 75, kBitmapUnflipped);
		Game.mPd->graphics->drawBitmap(Game.mResources.mMenuLogo, SCREEN_WIDTH/2 - 64 - 120, 75, kBitmapUnflipped);
		Game.mSplash.mY -= 5.0;
		if (Game.mSplash.mY < -SCREEN_HEIGHT)
		{
			// Load Sounds Part 4
			Game.mResources.mAudio.mSampleGameOver = Game.mPd->sound->sample->load("sound/gameover");

			Game.mMode = EMode_Menu;
		}
	}
}

void UpdateScoreboard()
{
	DrawGeneralBackground(0, 0, true);


	Game.mPd->graphics->setFont(Game.mResources.mFont);
	int x = SCREEN_WIDTH / 2;
	Game.mPd->graphics->fillRect(SCREEN_WIDTH / 2-120, 90, 240, 120, kColorWhite);
	Game.mPd->graphics->drawRect(SCREEN_WIDTH / 2-120, 90, 240, 120, kColorBlack);
	for (int i=0; i<3; i++)
	{
		int x = 130 + i * 70;
		DrawText(Game.mPd, MenuStrings[i+1], x, 100 , Game.mResources.mFont, true);
		for (int j=0; j<MAX_SCORES; j++)
		{
			int y = 120 + j * 15;
			int[64] buffer;
			strcpy(buffer, "");
			AppendIntPadded(buffer, Game.mScoreboard[i * MAX_SCORES + j], 4);
			DrawText(Game.mPd, buffer, x, y, Game.mResources.mFont, true);
		}
	}

	PDButtons current;
	PDButtons pushed;
	Game.mPd->system->getButtonState(&current, &pushed, NULL);
	if (pushed & kButtonA || pushed & kButtonB)
	{
		Game.mPd->sound->sampleplayer->setSample(Game.mSamplePlayer, Game.mResources.mAudio.mSampleMenuClick);
		Game.mPd->sound->sampleplayer->play(Game.mSamplePlayer, 1, 1.0);
		Game.mMode = EMode_Menu;
	}

}

void LoadResources()
{
	Game.mResources.mStageBackground = loadImageAtPath(Game.mPd, "images/StageBG");

	Game.mResources.mBalls = (LCDBitmap**)malloc(6 * sizeof(LCDBitmap*));
	Game.mResources.mBalls[0] = loadImageAtPath(Game.mPd, "images/Ball2");
	Game.mResources.mBalls[1] = loadImageAtPath(Game.mPd, "images/Ball4");
	Game.mResources.mBalls[2] = loadImageAtPath(Game.mPd, "images/Ball8");
	Game.mResources.mBalls[3] = loadImageAtPath(Game.mPd, "images/Ball16");
	Game.mResources.mBalls[4] = loadImageAtPath(Game.mPd, "images/Ball32");
	Game.mResources.mBalls[5] = loadImageAtPath(Game.mPd, "images/Ball64");

	Game.mResources.mAtomSelectedFX = (LCDBitmap**)malloc(3 * sizeof(LCDBitmap*));
	Game.mResources.mAtomSelectedFX[0] = loadImageAtPath(Game.mPd, "images/AtomHLa");
	Game.mResources.mAtomSelectedFX[1] = loadImageAtPath(Game.mPd, "images/AtomHLb");
	Game.mResources.mAtomSelectedFX[2] = loadImageAtPath(Game.mPd, "images/AtomHLc");

	Game.mResources.mGrabberFX = (LCDBitmap**)malloc(3 * sizeof(LCDBitmap*));
	Game.mResources.mGrabberFX[0] = loadImageAtPath(Game.mPd, "images/Ball_Selected0");
	Game.mResources.mGrabberFX[1] = loadImageAtPath(Game.mPd, "images/Ball_Selected1");
	Game.mResources.mGrabberFX[2] = loadImageAtPath(Game.mPd, "images/Ball_Selected2");

	Game.mResources.mExplosionFX = (LCDBitmap**)malloc(5 * sizeof(LCDBitmap*));
	Game.mResources.mExplosionFX[0] = loadImageAtPath(Game.mPd, "images/Explosion1");
	Game.mResources.mExplosionFX[1] = loadImageAtPath(Game.mPd, "images/Explosion2");
	Game.mResources.mExplosionFX[2] = loadImageAtPath(Game.mPd, "images/Explosion3");
	Game.mResources.mExplosionFX[3] = loadImageAtPath(Game.mPd, "images/Explosion4");
	Game.mResources.mExplosionFX[4] = loadImageAtPath(Game.mPd, "images/Explosion5");

	Game.mResources.mSocket = loadImageAtPath(Game.mPd, "images/Socket");

	Game.mResources.mMenuBackground = loadImageAtPath(Game.mPd, "images/MenuBG");
	Game.mResources.mMenuFrame = loadImageAtPath(Game.mPd, "images/MenuFrame");
	Game.mResources.mMenuTitle = loadImageAtPath(Game.mPd, "images/Title");
	Game.mResources.mMenuLogo = loadImageAtPath(Game.mPd, "images/RadLogo");
	Game.mResources.mMarkerMenu = loadImageAtPath(Game.mPd, "images/MarkerMenu");

	Game.mResources.mStageDamage = (LCDBitmap**)malloc(4 * sizeof(LCDBitmap*));
	Game.mResources.mStageDamage[0] = loadImageAtPath(Game.mPd, "images/StageOveraly_Damage3");
	Game.mResources.mStageDamage[1] = loadImageAtPath(Game.mPd, "images/StageOveraly_Damage2");
	Game.mResources.mStageDamage[2] = loadImageAtPath(Game.mPd, "images/StageOveraly_Damage1");
	Game.mResources.mStageDamage[3] = loadImageAtPath(Game.mPd, "images/StageOveraly_Damage0");

	Game.mResources.mArrow = loadImageAtPath(Game.mPd, "images/Arrow");

	int* outErr;
	Game.mResources.mFont = Game.mPd->graphics->loadFont("fonts/font-full-circle", &outErr);
	Game.mPd->graphics->setFont(Game.mResources.mFont);

	Game.mResources.mAudio.mSampleMenuSelect = NULL;
	Game.mResources.mAudio.mSampleMenuClick = NULL;
	Game.mResources.mAudio.mSampleInGameShoot = NULL;
	Game.mResources.mAudio.mSampleInGameGrab_Empty = NULL;
	Game.mResources.mAudio.mSampleInGameGrab_Full = NULL;
	Game.mResources.mAudio.mSampleInMergeFail = NULL;
	Game.mResources.mAudio.mSampleInMergeDone = NULL;
	Game.mResources.mAudio.mSampleGameOver = NULL;
	Game.mResources.mAudio.mSampleCountdown3 = NULL;
	Game.mResources.mAudio.mSampleCountdown2 = NULL;
	Game.mResources.mAudio.mSampleCountdown1 = NULL;

	// Load Sounds Part 1
	Game.mResources.mAudio.mSampleMenuSelect = Game.mPd->sound->sample->load("sound/menuselect");
	Game.mResources.mAudio.mSampleMenuClick = Game.mPd->sound->sample->load("sound/menuclick");
	Game.mResources.mAudio.mSampleInGameGrab_Empty = Game.mPd->sound->sample->load("sound/grabempty");
	Game.mResources.mAudio.mSampleInGameGrab_Full = Game.mPd->sound->sample->load("sound/grabfull");
}

void InitGame(PlaydateAPI* pd)
{
	Game.mPd = pd;
	Game.mSamplePlayer = Game.mPd->sound->sampleplayer->newPlayer();
	srand(pd->system->getSecondsSinceEpoch(NULL));
	LoadResources();
	Game.mMode = EMode_SplashScreen;

	Game.mSplash.mX = -SCREEN_WIDTH;
	Game.mSplash.mY = 0;
	Game.mSplash.mFlag = 0;
	Game.mSplash.mTicks = 0;

	Game.mMenu.mIndexSel = 0;
	LoadScoreboard();
}

void CleanupGame()
{
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleCountdown1);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleCountdown2);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleCountdown3);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleMenuClick);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleMenuSelect);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleInGameGrab_Empty);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleInGameGrab_Full);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleInGameShoot);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleInMergeDone);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleInMergeFail);
	FreeSampleSafe(Game.mPd, Game.mResources.mAudio.mSampleGameOver);

	Game.mPd->sound->sampleplayer->freePlayer(Game.mSamplePlayer);
	Game.mPd->graphics->freeBitmap(Game.mResources.mStageBackground);
	Game.mPd->graphics->freeBitmap(Game.mResources.mSocket);
	Game.mPd->graphics->freeBitmap(Game.mResources.mMenuBackground);
	Game.mPd->graphics->freeBitmap(Game.mResources.mMenuFrame);
	Game.mPd->graphics->freeBitmap(Game.mResources.mMenuTitle);
	Game.mPd->graphics->freeBitmap(Game.mResources.mMenuLogo);
	Game.mPd->graphics->freeBitmap(Game.mResources.mArrow);

	for (int i=0; i<6; i++)
	{
		Game.mPd->graphics->freeBitmap(Game.mResources.mBalls[i]);
	}
	for (int i = 0; i < 3; i++)
	{
		Game.mPd->graphics->freeBitmap(Game.mResources.mGrabberFX[i]);
		Game.mPd->graphics->freeBitmap(Game.mResources.mAtomSelectedFX[i]);
	}
	for (int i = 0; i < 4; i++)
	{
		Game.mPd->graphics->freeBitmap(Game.mResources.mStageDamage[i]);
	}

	free(Game.mResources.mGrabberFX);
	free(Game.mResources.mStageDamage);
	free(Game.mResources.mAtomSelectedFX);
	free(Game.mResources.mBalls);
}

int Update(void* ud)
{
	Game.mPd->graphics->clear(1);
	switch (Game.mMode)
	{
	case EMode_SplashScreen:
		UpdateSplashScreen();
		break;
	case EMode_Menu:
		UpdateMenu();
		break;
	case EMode_Scoreboard:
		UpdateScoreboard();
		break;
	case EMode_InGame:
		StageUpdate(&Stage);
		break;
	case EMode_Tutorial:
		StageUpdateTutorial(&Stage);
		break;
	default:
		break;
	}
	Game.mPd->sprite->updateAndDrawSprites();
	return 1;
}
