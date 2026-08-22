#ifndef YCGB_BOXES_H_INCLUDED
#define YCGB_BOXES_H_INCLUDED
#include "../render.h"
#include "../game.h"
#include "common.h"

void updateProcBoxes(PlaydateAPI* _pd);
bool tickBoxes(PlaydateAPI* _pd, bool _doInit);
#endif
