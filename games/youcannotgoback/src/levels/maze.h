#ifndef YCGB_MAZE_H_INCLUDED
#define YCGB_MAZE_H_INCLUDED
#include "../render.h"
#include "../game.h"
#include "common.h"

void updateProcMaze(PlaydateAPI* _pd);
bool tickMaze(PlaydateAPI* _pd, bool _doInit);
#endif
