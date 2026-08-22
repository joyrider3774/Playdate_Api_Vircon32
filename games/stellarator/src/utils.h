#ifndef UTILS_H
#define UTILS_H

#include "pd_api.h"

// Ported for the Vircon32 dialect - see games/stellarator/README.md.
//  - `#include <stdio.h>`/`<stdbool.h>` dropped: no stdio.h on this
//    platform at all, and `bool`/`true`/`false` are native keywords here
//    (VIRCON32_C_DIALECT.md), no header needed.
//  - `const char*` -> `int*` throughout (this shim's function-pointer
//    typedefs are non-const, matching every other port in this project).
//  - `typedef struct {...} Name;` (anonymous struct + typedef) is
//    REJECTED by this dialect's compiler - every struct below became a
//    named `struct Name {...};`, used directly as `Name` per this
//    dialect's C++-style struct-declares-a-type rule (no further call-site
//    changes needed - the type name is unchanged).
//  - `Perpendicular` returned `Vec2f` (2 words) BY VALUE - a hard compile
//    error on this platform (function boundaries are one word only, see
//    VIRCON32_C_DIALECT.md's §15 "PDRect"-style out-pointer idiom). Reworked
//    to an out-pointer form; its one call site (stage.c) updated to match.
//  - The whole procedural-audio-synthesis section (`AudioNoteData`/
//    `EAudioNoteShape`/`CreateAudioSample`/`_CreateAudioSample`) is REMOVED
//    - Vircon32's SPU has no opcode to create/upload a sound at runtime at
//    all (same hardware limitation already documented for runtime bitmap
//    creation, shim/pd_impl_bitmap.h's newBitmap()), so this game's 11
//    sounds are baked to WAV at build time instead (see
//    tools/gen_sounds.py) and loaded via `pd->sound->sample->load()` - a
//    real, already-implemented bridge (see src/game.c's own comment on
//    its call sites).

float RandomFloat();
float Clamp(float value, float minValue, float maxValue);

struct Vec2f
{
	float x;
	float y;
};

float ModuleSqr(Vec2f* vec);
float Module(Vec2f* vec);
float Dot(Vec2f* v1, Vec2f* v2);
void Perpendicular(Vec2f* v, Vec2f* outResult);
LCDBitmap* loadImageAtPath(PlaydateAPI* pd, int* path);

struct SAnimatedSprite
{
	LCDBitmap** mBitmaps;
	int mNumberFrames;
	int mCurrentFrame;
	int mFramesPerSprite;
	int mFrameCount;
	int mFlipFlag;
	bool mLoop;
	bool mHasfinished;
};

void ResetAnimationSprite(SAnimatedSprite* animatedSprite);
void CreateAnimationSprite(LCDBitmap** bitmaps, int numberFrames, int framesPerSprite, SAnimatedSprite* outResult);

void DrawText(PlaydateAPI* pd, int* str, float x, float y, LCDFont* font, bool centered);
void DrawAnimatedSprite(PlaydateAPI* pd, SAnimatedSprite* animatedData, float x, float y);
void DrawAnimatedSpriteRotated(PlaydateAPI* pd, SAnimatedSprite* animatedData, float x, float y, float angle);

// no printf family exists on this platform - decimal-string helpers used
// throughout game.c/stage.c instead of snprintf's "%04d"/"%02d" formats.
void AppendIntPadded(int* buf, int value, int width);

#define FreeSampleSafe(pd, audioSample) if (audioSample != NULL) pd->sound->sample->freeSample(audioSample)

#endif
