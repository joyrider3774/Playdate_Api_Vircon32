#ifndef YCGB_ARROWS_H_INCLUDED
#define YCGB_ARROWS_H_INCLUDED
#include "../render.h"
#include "../game.h"

// Options_t - no enum keyword on this dialect
#define kN 0
#define kE 1
#define kS 2
#define kW 3
#define kNE 4
#define kSE 5
#define kSW 6
#define kNW 7

void updateProcArrows(PlaydateAPI* _pd);
bool tickArrows(PlaydateAPI* _pd, bool _doInit);
#endif
