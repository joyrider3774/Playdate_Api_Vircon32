//
//  draw.h
//
#ifndef level_draw_h
#define level_draw_h

#include "draw_planets.h"
#include "draw_ui.h"
#include "gravity.h"
#include "pd_api.h"

void cameraShake(bool doShake);

void setBackgroundImage(LCDBitmap* newImage);
void drawBackgroundImage(void);

// Vec2F/Player/Target were passed by value upstream (2/4/3 words, all over
// this dialect's 1-word function-boundary limit) -> pointers.
void drawMothership(Vec2F* pos, float degrees);
void drawPlayer(Player* player);
void drawTarget(Target* target, float offsetDegrees);
void drawWalls(Wall* walls, int len);

// `body` is copied internally exactly like upstream's by-value parameter
// used to be (the function simulates the copy forward, and must NOT mutate
// the caller's real Player) - see draw.c's own comment on this function.
void drawTrajectory(Player* body, Planet* planets, int planetsLen, Wall* walls, int wallsLen, int count, int spacing);

#endif /* level_draw_h */
