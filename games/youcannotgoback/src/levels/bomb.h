#ifndef YCGB_BOMB_H_INCLUDED
#define YCGB_BOMB_H_INCLUDED
#include "../render.h"
#include "../game.h"

void updateProcBomb(PlaydateAPI* _pd);
bool tickBomb(bool _doInit);
void bombTimer(void);
#endif
