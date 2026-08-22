#ifndef YCGB_GAMBLE_H_INCLUDED
#define YCGB_GAMBLE_H_INCLUDED
#include "../render.h"
#include "../game.h"
#include "common.h"

// GambleOutcomes_t - no enum keyword on this dialect, converted to #defines
#define kClover 0
#define kUnlockShortcut 1
#define kGiveClue 2
#define kDifficultyUp 3
#define kEvilWind 4
#define kInstantDeath 5
#define kNGambleTypes 6

void updateProcGamble(PlaydateAPI* _pd);
bool tickGamble(bool _doInit);
#endif
