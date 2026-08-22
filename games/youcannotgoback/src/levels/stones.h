#ifndef YCGB_STONES_H_INCLUDED
#define YCGB_STONES_H_INCLUDED
#include "../render.h"
#include "../game.h"
#include "common.h"

void updateProcStones(PlaydateAPI* _pd);
bool tickStones(PlaydateAPI* _pd, bool _doInit);
#endif
