#ifndef GAME_H
#define GAME_H

#include "pd_api.h"
#include "stage.h"

#define SCREEN_WIDTH 400
#define SCREEN_HEIGHT 240

#define MAX_SCORES 5

// `typedef enum {...} EMode;` -> `#define` constants + `typedef int EMode;`
// (this project's established convention throughout, avoiding this
// dialect's int->enum implicit-conversion restriction - see
// games/bullethell/src/powerups.h for the same pattern).
#define EMode_SplashScreen 0
#define EMode_Menu 1
#define EMode_InGame 2
#define EMode_Scoreboard 3
#define EMode_Tutorial 4
typedef int EMode;

// The nested anonymous-struct-typed members of the original SGame
// (`struct { int mIndexSel; } mMenu;` etc.) hit the same "anonymous
// struct/union member" rejection as top-level `typedef struct {...}
// Name;` (VIRCON32_C_DIALECT.md ss17.1 confirms this for unions
// specifically - "expected a type" - and the top-level typedef case for
// structs generally; treated the same way here defensively). Given real
// named struct types instead, used as plain fields below.
struct SGameMenu
{
	int mIndexSel;
};

struct SGameSplash
{
	float mX;
	float mY;
	int mTicks;
	int mFlag;
	SBall* balls;
};

struct SGameAudio
{
	AudioSample* mSampleMenuSelect;
	AudioSample* mSampleMenuClick;
	AudioSample* mSampleInGameShoot;
	AudioSample* mSampleInGameGrab_Empty;
	AudioSample* mSampleInGameGrab_Full;
	AudioSample* mSampleInMergeFail;
	AudioSample* mSampleInMergeDone;
	AudioSample* mSampleGameOver;
	AudioSample* mSampleCountdown3;
	AudioSample* mSampleCountdown2;
	AudioSample* mSampleCountdown1;
};

struct SGameResources
{
	LCDBitmap* mMenuBackground;
	LCDBitmap* mMenuTitle;
	LCDBitmap* mMenuLogo;
	LCDBitmap* mMenuFrame;
	LCDBitmap* mMarkerMenu;

	LCDBitmap* mStageBackground;
	LCDBitmap** mStageDamage;
	LCDBitmap** mBalls;
	LCDBitmap** mAtomSelectedFX;
	LCDBitmap** mGrabberFX;
	LCDBitmap** mExplosionFX;
	LCDBitmap* mSocket;
	LCDBitmap* mArrow;

	LCDFont* mFont;

	SGameAudio mAudio;
};

struct SGame
{
	PlaydateAPI* mPd;
	EMode mMode;

	SGameMenu mMenu;
	SGameSplash mSplash;

	int[3*MAX_SCORES] mScoreboard;

	SGameResources mResources;

	SamplePlayer* mSamplePlayer;
};


// Game data
extern SGame Game;

int Update(void* ud);
void InitGame(PlaydateAPI* pd);
void CleanupGame();
void AddScore(int score, int level);

#endif
