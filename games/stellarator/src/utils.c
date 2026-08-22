#include "math.h"
#include "string.h"
#include "utils.h"

// Ported for the Vircon32 dialect - see this directory's own header
// comment in utils.h for the full rationale. Additional notes specific to
// this file:
//  - `rand() / (RAND_MAX + 1.0f)` (RandomFloat) can't be used as-is: this
//    platform's `misc.h` rand() returns a raw signed 32-bit RNG register
//    value with no documented range/RAND_MAX constant at all (unlike
//    glibc's rand()). Rewritten as `abs(rand()) % N / (float)N` for a
//    known-non-negative, known-range result - a platform adaptation, not a
//    behavior change (still uniform-ish float in [0,1)).
//  - `cosf`/`sinf` -> `cos`/`sin` (this platform's math.h has no separate
//    f-suffixed float overloads - `float` is the only floating type, so
//    `sin`/`cos` already take/return float).

float RandomFloat()
{
	return (abs(rand()) % 1000000) / 1000000.0;
}

float Clamp(float value, float minValue, float maxValue)
{
	if (value < minValue) return minValue;
	if (value > maxValue) return maxValue;
	return value;
}

float ModuleSqr(Vec2f* vec)
{
	return vec->x * vec->x + vec->y * vec->y;
}

float Module(Vec2f* vec)
{
	return sqrt(ModuleSqr(vec));
}

float Dot(Vec2f* v1, Vec2f* v2)
{
	return v1->x * v2->x + v1->y * v2->y;
}

void Perpendicular(Vec2f* v, Vec2f* outResult)
{
	outResult->x = -v->y;
	outResult->y = v->x;
}

LCDBitmap* loadImageAtPath(PlaydateAPI* pd, int* path)
{
	int* outErr = NULL;
	LCDBitmap* img = pd->graphics->loadBitmap(path, &outErr);
	if (outErr != NULL)
	{
		pd->system->logToConsole("Error loading image");
	}
	return img;
}

void DrawAnimatedSpriteRotated(PlaydateAPI* pd, SAnimatedSprite* animatedData, float x, float y, float angle)
{
	if (animatedData->mHasfinished)
	{
		return;
	}

	animatedData->mFrameCount++;
	if (animatedData->mFrameCount >= animatedData->mFramesPerSprite)
	{
		if (!animatedData->mLoop && animatedData->mCurrentFrame == animatedData->mNumberFrames - 1)
		{
			animatedData->mHasfinished = true;
		}
		else
		{
			animatedData->mCurrentFrame = (animatedData->mCurrentFrame + 1) % animatedData->mNumberFrames;
			animatedData->mFrameCount = 0;
		}
	}
	pd->graphics->drawRotatedBitmap(animatedData->mBitmaps[animatedData->mCurrentFrame], x, y, angle, 0.5, 0.5, 1.0, 1.0);
}

void DrawAnimatedSprite(PlaydateAPI* pd, SAnimatedSprite* animatedData, float x, float y)
{
	DrawAnimatedSpriteRotated(pd, animatedData, x, y, 0.0);
}

void ResetAnimationSprite(SAnimatedSprite* animatedSprite)
{
	animatedSprite->mCurrentFrame = 0;
	animatedSprite->mFrameCount = 0;
	animatedSprite->mHasfinished = false;
}

void CreateAnimationSprite(LCDBitmap** bitmaps, int numberFrames, int framesPerSprite, SAnimatedSprite* outResult)
{
	outResult->mBitmaps = bitmaps;
	outResult->mNumberFrames = numberFrames;
	outResult->mFramesPerSprite = framesPerSprite;
	outResult->mFlipFlag = kBitmapUnflipped;
	outResult->mLoop = true;
	ResetAnimationSprite(outResult);
}

// NOTE: faithfully preserves an upstream quirk - if font != NULL and
// centered == false, nothing is drawn at all (no plain-left-aligned path
// inside that branch). Every DrawText call site in this game always
// passes centered=true, so this dead path is never actually exercised
// upstream either - kept as-is rather than "fixed", to match real
// hardware's behavior exactly in the hypothetical case it ever mattered.
void DrawText(PlaydateAPI* pd, int* str, float x, float y, LCDFont* font, bool centered)
{
	int strLength = strlen(str);
	if (font != NULL)
	{
		if (centered)
		{
			int txtWidth = pd->graphics->getTextWidth(font, str, strLength, kASCIIEncoding, 0);
			pd->graphics->drawText(str, strLength, kASCIIEncoding, x - txtWidth / 2, y);
		}
	}
	else
	{
		pd->graphics->drawText(str, strLength, kASCIIEncoding, x, y);
	}
}

// no printf family exists on this platform - zero-pads `value` to at
// least `width` digits (width 0/1 = no padding) and appends it to `buf`
// via itoa (string.h). Assumes value >= 0 (true for every call site in
// this game - scores/times/counts).
void AppendIntPadded(int* buf, int value, int width)
{
	int[16] tmp;
	itoa(value, tmp, 10);
	int len = strlen(tmp);
	for (int i = len; i < width; i++)
	{
		strcat(buf, "0");
	}
	strcat(buf, tmp);
}
