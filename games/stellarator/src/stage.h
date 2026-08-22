#ifndef STAGE_H
#define STAGE_H

#include "utils.h"
#include "ball.h"

#define MAX_EXPLOSIONS_FX 3

// `typedef struct {...} Name;` -> named `struct Name {...};` throughout
// (rejected by this dialect, see utils.h). `unsigned int` -> `int`.
// `Type name[N];` -> `Type[N] name;` (this dialect's array declaration
// order, VIRCON32_C_DIALECT.md).
struct SStageConfig
{
	int mLevel;
	int mMaxSlots;
	int mMaxBalls;
	int mSpawnMinBalls;
	int mSpawnDelayMin;
	int mSpawnDelayMax;
};

struct SStage
{
	int mLevel;
	int mCountdown;
	bool mIsPaused;
	bool mIsGameOver;
	SBall* mBalls;
	int mNumberBalls;
	int mMaxNumberBalls;
	int mScore;
	SBall** mBallsInSlots;
	SBall* mBallGrabbed;

	int mMaxSlots;
	int mSlotSelected;
	int mSpawnMinBalls;
	int mSpawnDelayMin;
	int mSpawnDelayDelta;

	int mTicks;
	int mTickNextSpawn;
	Vec2f mAimDirection;
	Vec2f mHookPos;
	Vec2f mAnchorPos;
	float mGunAngle;
	int mIsGrabbing;
	SAnimatedSprite mGrabberSprite;
	int mNextId;

	SAnimatedSprite[MAX_EXPLOSIONS_FX] mExplosionsFX;
	Vec2f[MAX_EXPLOSIONS_FX] mPosExplosions;
	bool[MAX_EXPLOSIONS_FX] mExplosionsActive;
	int mLastExplosionInd;

	int mTutorialStage;
};

void StageInit(SStage* stage, SStageConfig* config);
void StageClear(SStage* stage);
void StageUpdateTutorial(SStage* stage);
void StageUpdate(SStage* stage);
#endif
