#ifndef YCGB_MATHS_H_INCLUDED
#define YCGB_MATHS_H_INCLUDED
#include "../render.h"
#include "../game.h"
#include "common.h"

// MathsPuzzle_t - no enum keyword on this dialect
#define kAdd 0
#define kNMathsPuzzles 1

void updateProcMaths(PlaydateAPI* _pd);
bool tickMaths(PlaydateAPI* _pd, bool _doInit);
#endif
