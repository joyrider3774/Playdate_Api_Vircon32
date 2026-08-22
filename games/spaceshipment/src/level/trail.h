//
//  trail.h
//
#ifndef trail_h
#define trail_h

#include "gravity.h"

void resetTrail(void);

void addNextTrailPosition(Vec2F* pos);
void plotTrailX(Vec2F* pos);
void plotTrailRestart(Vec2F* pos);

void drawTrail(void);

#endif /* trail_h */
