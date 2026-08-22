#ifndef BALL_H
#define BALL_H
#include "pd_api.h"
#include "utils.h"

// `typedef struct {...} SBall;` -> named `struct SBall {...};` (rejected
// by this dialect, see utils.h's header comment). `unsigned int` -> `int`
// (no unsigned types on this platform).
struct SBall
{
	float mRadius;
	Vec2f mVel;
	Vec2f mPos;
	float mAngle;
	bool mUpdatePhysics;
	bool mCanMerge;
	int mEnergy;
	SAnimatedSprite mFXCanMerge;
	int mId;
};

#endif
