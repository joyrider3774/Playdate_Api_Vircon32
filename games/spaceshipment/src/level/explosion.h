//
// explosion.h
//
#ifndef level_explosion_h
#define level_explosion_h

#include "gravity.h"

// Vec2F was passed by value upstream (2 words > 1-word limit) -> pointer
void newExplosion(Vec2F* pos);
void processExplosionPhysics(Planet* planets, int planetsLen);
void drawExplosion(void);

#endif /* level_explosion_h */
