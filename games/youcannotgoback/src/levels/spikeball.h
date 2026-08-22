#ifndef YCGB_SPIKEBALL_H_INCLUDED
#define YCGB_SPIKEBALL_H_INCLUDED
#include "../render.h"
#include "../game.h"
#include "common.h"

void updateProcSpikeball(PlaydateAPI* _pd);
bool tickSpikeball(PlaydateAPI* _pd, bool _doInit);
#endif
